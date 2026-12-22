#!/usr/bin/env python3
"""Focused tests for tools/action_profiles.py."""

import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent


def generate(rows):
    with tempfile.TemporaryDirectory() as directory:
        source = pathlib.Path(directory) / "profiles.tsv"
        output = pathlib.Path(directory) / "profiles.inc"
        source.write_text("\n".join(rows) + "\n", encoding="utf-8")
        subprocess.run(
            [sys.executable, str(ROOT / "tools" / "action_profiles.py"), str(source),
             str(output), str(ROOT / "src" / "action_probe_verbs.def")],
            check=True,
        )
        return output.read_text(encoding="utf-8")


def test_mixed_vroute_drops_the_mask():
    text = generate([
        "2\t194\t257\t0\t0\t00000000\t0\tVROUTE\t3",
        "2\t194\t257\t0\t0\t00000000\t0",
    ])
    assert "ACTION_VERTICAL_ROUTE_MASK_COUNT 0u" in text, text


def test_verified_vroutes_intersect():
    text = generate([
        "2\t194\t257\t0\t0\t00000000\t0\tVROUTE\t3",
        "2\t194\t257\t0\t0\t00000000\t0\tVROUTE\t1",
    ])
    assert "ACTION_VERTICAL_ROUTE_MASK_COUNT 1u" in text, text
    assert "{2, 194, 257, 0, 0, 1, 0x00000000u}," in text, text


def test_previews_need_full_agreement():
    key = "0\t10\t20\t10\t0\t00000000"
    examine, take = "\tExamine\texamine\t-\t0", "\tTake\ttake\t-\t0"
    more = "\tMore actions...\t-\t-\t8"
    agreed = generate([key + "\t3" + examine + take + more] * 2)
    assert "{0, 10, 20, 1, 10, 0," in agreed, agreed
    assert "    {3, {0, 1, 2}}," in agreed, agreed
    mixed = generate([key + "\t3" + examine + take + more, key + "\t2" + examine + more])
    assert "{0, 10, 20, 0, 10, 0," in mixed, mixed
    nothing = generate([key + "\t0"])
    assert "{0, 10, 20, 0, 10, 0," in nothing, nothing


def test_carried_previews_reach_other_rooms():
    def row(room, *names):
        return (f"0\t{room}\t20\t4\t1\t00000000\t{len(names)}" +
                "".join(f"\t{name}\t{name.lower()}\t-\t0" for name in names))
    assert "{0, 0, 20, 1, 4, 1," in generate([row(10, "Drop"), row(11, "Drop")])
    assert "{0, 0, 20," not in generate([row(10, "Drop")])
    assert "{0, 0, 20," not in generate([row(10, "Drop"), row(11, "Drop", "Shake")])


def test_negative_fields_rejected():
    rows = [
        "-1\t0\t0\t0\t0\t00000000\t0",
        "0\t-1\t0\t0\t0\t00000000\t0",
        "0\t0\t-1\t0\t0\t00000000\t0",
        "0\t0\t0\t-1\t0\t00000000\t0",
        "0\t0\t0\t0\t-1\t00000000\t0",
        "0\t0\t0\t0\t0\t-1\t0",
    ]
    with tempfile.TemporaryDirectory() as directory:
        source = pathlib.Path(directory) / "profiles.tsv"
        output = pathlib.Path(directory) / "profiles.inc"
        for row in rows:
            source.write_text(row + "\n", encoding="utf-8")
            result = subprocess.run(
                [sys.executable, str(ROOT / "tools" / "action_profiles.py"), str(source),
                 str(output), str(ROOT / "src" / "action_probe_verbs.def")],
                text=True, capture_output=True,
            )
            assert result.returncode != 0, (row, result.stdout + result.stderr)


def test_verified_menu_requires_full_agreement():
    key = "0\t75\t100\t75\t0\t00415000"
    more = "\tMore actions...\t-\t-\t8"
    complete = key + "\t2\tRead\tread\t-\t0" + more
    changed = key + "\t2\tRead...\tread\t-\t2" + more
    assert '(const Action[]){' in generate([complete, complete])
    assert '(const Action[]){' not in generate([complete, changed])


def test_gazebo_table_only_probes_the_optional_take():
    key = "1\t16\t178\t16\t0\t00044900"
    examine = "\tExamine\texamine\t-\t0"
    more = "\tMore actions...\t-\t-\t8"
    with_take = key + "\t3" + examine + "\tTake\ttake\t-\t0" + more
    without_take = key + "\t2" + examine + more
    assert "0x00000002u, (const Action[]){" in generate([with_take, without_take])
    assert "0x00000000u, (const Action[]){" in generate([without_take])
    assert "(const Action[]){" not in generate([with_take])
    changed = key + "\t2\tSmell\tsmell\t-\t0" + more
    assert "(const Action[]){" not in generate([with_take, without_take, changed])


def test_place_mat_revalidates_move_and_take():
    key = "1\t46\t100\t46\t0\t00064904"
    base = "\tExamine\texamine\t-\t0\tTake\ttake\t-\t0"
    moving = "\tPull\tpull\t-\t0\tMove\tmove\t-\t0"
    end = "\tSmell\tsmell\t-\t0\tMore actions...\t-\t-\t8"
    with_key = key + "\t6" + base + moving + end
    without_key = key + "\t4" + base + end
    assert "0x0000000eu, (const Action[]){" in generate([with_key, without_key])
    assert "(const Action[]){" not in generate([with_key])
    changed = without_key.replace("Smell\tsmell", "Read\tread")
    assert "(const Action[]){" not in generate([with_key, without_key, changed])


def test_carried_lookup_requires_agreement_across_rooms():
    menu = ("\t6\tExamine\texamine\t-\t0\tDrop\tdrop\t-\t0"
            "\tPut in...\tput\tin\t2\tShake\tshake\t-\t0\tSmell\tsmell\t-\t0"
            "\tMore actions...\t-\t-\t8")
    first = "0\t64\t96\t4\t1\t00020000" + menu
    second = "0\t75\t96\t4\t1\t00020000" + menu
    assert generate([first, second]).count("(const Action[]){") == 2
    assert "(const Action[]){" not in generate([first])
    assert "(const Action[]){" not in generate([first, second.replace("Shake\tshake", "Read\tread")])


if __name__ == "__main__":
    test_mixed_vroute_drops_the_mask()
    test_verified_vroutes_intersect()
    test_previews_need_full_agreement()
    test_carried_previews_reach_other_rooms()
    test_negative_fields_rejected()
    test_verified_menu_requires_full_agreement()
    test_gazebo_table_only_probes_the_optional_take()
    test_place_mat_revalidates_move_and_take()
    test_carried_lookup_requires_agreement_across_rooms()
    print("action_profiles tests passed.")
