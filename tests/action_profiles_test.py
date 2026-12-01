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


if __name__ == "__main__":
    test_mixed_vroute_drops_the_mask()
    test_verified_vroutes_intersect()
    test_negative_fields_rejected()
    print("action_profiles tests passed.")
