#!/usr/bin/env python3
"""Generate every scene list in the build from data/scenes.tsv.

The manifest has one row per background, in the order the backgrounds sit in
the ROM. Its columns:

  name        the art_<name> symbol and the build/<name>.rgb555 file
  source      the PNG in assets/ when it is not <name>.png
  flip        "horizontal" to mirror the source PNG
  zork2_room  the Zork II story room this background shows by default
  floor_left_*, floor_right_*
              where figures stand: left and right ground contacts, in pixels

Dropped items may lie up to 45 pixels past each contact. Where that would put
them in water, over a drop or in front of a cage, data/item-floors.tsv gives the
solid ground instead: its left and right ends, and a gap in the middle to avoid
(both 0 for none).

Commands:

  scenes.py def OUTPUT.def     X-macro list read by scenes.S, scenes.h, the
                               Zork II room table, the floor table, test stubs
  scenes.py make OUTPUT.mk     Makefile fragment and per-image input stamps
  scenes.py input NAME.stamp   restore a missing per-image input stamp
  scenes.py host OUTPUT.S      host-linkable assembly of the compiled art
"""

import csv
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "data" / "scenes.tsv"
COLUMNS = [
    "name", "source", "flip", "zork2_room",
    "floor_left_x", "floor_left_y", "floor_right_x", "floor_right_y",
]
FLOOR = COLUMNS[4:]
ITEM_FLOORS = ROOT / "data" / "item-floors.tsv"
ITEM_COLUMNS = ["scene", "min_x", "max_x", "gap_left", "gap_right"]
ITEM_REACH = 45


class ManifestError(Exception):
    pass


def read_scenes(path=MANIFEST):
    with open(path, newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle, delimiter="\t")
        if reader.fieldnames != COLUMNS:
            raise ManifestError(f"{path}: expected columns {COLUMNS}, found {reader.fieldnames}")
        rows = list(reader)
    seen = set()
    for line, row in enumerate(rows, start=2):
        name = row["name"]
        where = f"{path}:{line}"
        if not name.isidentifier():
            raise ManifestError(f"{where}: scene name {name!r} is not a C identifier")
        if name in seen:
            raise ManifestError(f"{where}: scene {name} is listed twice")
        seen.add(name)
        if row["flip"] not in ("", "horizontal"):
            raise ManifestError(f"{where}: flip must be empty or horizontal")
        if row["zork2_room"] and not row["zork2_room"].isdigit():
            raise ManifestError(f"{where}: zork2_room must be a number")
        floor = [row[column] for column in FLOOR]
        if any(floor) and not all(value.isdigit() for value in floor):
            raise ManifestError(f"{where}: give all four floor numbers or none")
        row["source"] = row["source"] or name
    return rows


def read_item_floors(rows, path=ITEM_FLOORS):
    floors = {row["name"] for row in rows if row["floor_left_x"]}
    limits = {}
    with open(path, newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle, delimiter="\t")
        if reader.fieldnames != ITEM_COLUMNS:
            raise ManifestError(f"{path}: expected columns {ITEM_COLUMNS}, found {reader.fieldnames}")
        for line, row in enumerate(reader, start=2):
            where = f"{path}:{line}"
            if row["scene"] not in floors or row["scene"] in limits:
                raise ManifestError(f"{where}: {row['scene']} is listed twice or has no floor in the scene manifest")
            values = [row[column] or "" for column in ITEM_COLUMNS[1:]]
            if not all(value.isdigit() for value in values):
                raise ManifestError(f"{where}: give all four numbers")
            min_x, max_x, gap_left, gap_right = map(int, values)
            if not (min_x < max_x < 240 and (gap_left == gap_right == 0 or min_x < gap_left < gap_right < max_x)):
                raise ManifestError(f"{where}: the ground or its gap is out of order")
            limits[row["scene"]] = (min_x, max_x, gap_left, gap_right)
    return limits


def write_def(rows, output):
    item_floors = read_item_floors(rows)
    lines = [
        "/* Generated from data/scenes.tsv by tools/scenes.py. Do not edit.",
        "   Define any of these macros before including this file; the others",
        "   expand to nothing. Rows keep the manifest's (ROM) order. */",
        "#ifndef SCENE_ART",
        "#define SCENE_ART(name)",
        "#endif",
        "#ifndef SCENE_ZORK2_ROOM",
        "#define SCENE_ZORK2_ROOM(name, room)",
        "#endif",
        "#ifndef SCENE_FLOOR",
        "#define SCENE_FLOOR(name, left_x, left_y, right_x, right_y, min_x, max_x, gap_left, gap_right)",
        "#endif",
    ]
    for row in rows:
        name = row["name"]
        lines.append(f"SCENE_ART({name})")
        if row["zork2_room"]:
            lines.append(f"SCENE_ZORK2_ROOM({name}, {row['zork2_room']})")
        if row["floor_left_x"]:
            floor = ", ".join(row[column] for column in FLOOR)
            limits = item_floors.get(name) or (
                max(2, int(row["floor_left_x"]) - ITEM_REACH),
                min(238, int(row["floor_right_x"]) + ITEM_REACH), 0, 0)
            floor += "".join(f", {limit}" for limit in limits)
            lines.append(f"SCENE_FLOOR({name}, {floor})")
    lines += [
        "#undef SCENE_ART",
        "#undef SCENE_ZORK2_ROOM",
        "#undef SCENE_FLOOR",
    ]
    return lines


def scene_input(row):
    return f"{row['source']}\t{row['flip']}"


def write_input(rows, output):
    for row in rows:
        if row["name"] == output.stem:
            return [scene_input(row)]
    raise ManifestError(f"unknown scene: {output.stem}")


def write_make(rows, output):
    inputs = output.parent / "scene-inputs"
    inputs.mkdir(exist_ok=True)
    lines = [
        "# Generated from data/scenes.tsv by tools/scenes.py. Do not edit.",
        "build/scene-inputs/%.stamp: | build/scenes.mk",
        "\t@mkdir -p $(@D)",
        "\t$(PYTHON) tools/scenes.py input $@",
        "",
        "SCENE_RGB = \\",
    ]
    lines += [f"    build/{row['name']}.rgb555 \\" for row in rows]
    lines.append("")
    for row in rows:
        name = row["name"]
        stamp = inputs / f"{name}.stamp"
        value = scene_input(row) + "\n"
        # Scene placement and story metadata leave the conversion inputs unchanged.
        if not stamp.exists() or stamp.read_text(encoding="utf-8") != value:
            stamp.write_text(value, encoding="utf-8")
        flip = " --flip-horizontal" if row["flip"] else ""
        lines += [
            f"build/{name}.rgb555: assets/{row['source']}.png build/scene-inputs/{name}.stamp"
            " tools/scene.py Makefile | build",
            f"\t$(PYTHON) tools/scene.py{flip} $< $@",
        ]
    return lines


def write_host(rows, output):
    # The host tests link on both macOS (Mach-O) and Linux (ELF). Keep the
    # generated assembly portable: Mach-O needs __DATA,__const and a leading
    # underscore; ELF needs .rodata and no underscore.
    lines = [
        "#ifdef __APPLE__",
        ".section __DATA,__const",
        "#define ART_SYM(x) _##x",
        "#else",
        ".section .rodata",
        "#define ART_SYM(x) x",
        "#endif",
    ]
    for row in rows:
        name = row["name"]
        asset = ROOT / "build" / f"{name}.rgb555"
        if not asset.is_file():
            raise ManifestError(f"missing compiled scene art: {asset}")
        lines += [
            ".p2align 2",
            f".globl ART_SYM(art_{name})",
            f"ART_SYM(art_{name}):",
            f'.incbin "build/{name}.rgb555"',
        ]
    return lines


WRITERS = {"def": write_def, "make": write_make, "input": write_input, "host": write_host}


def main(argv):
    if len(argv) != 3 or argv[1] not in WRITERS:
        raise SystemExit(f"usage: scenes.py {{{','.join(WRITERS)}}} OUTPUT")
    output = Path(argv[2])
    try:
        rows = read_scenes()
        lines = WRITERS[argv[1]](rows, output)
    except ManifestError as error:
        raise SystemExit(f"scenes.py: {error}")
    output.write_text("\n".join(lines) + "\n", encoding="utf-8")
    if argv[1] == "input":
        print(f"Wrote conversion inputs for {output.stem} to {output}")
    else:
        print(f"Wrote {argv[1]} list of {len(rows)} backgrounds to {output}")


if __name__ == "__main__":
    main(sys.argv)
