#!/usr/bin/env python3
"""Error-path tests for the remaining Python tools."""

import pathlib
import struct
import sys
import tempfile

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))

from tools.rom import fix  # noqa: E402
from tools.scene import convert  # noqa: E402
from tools.encounters import make_pose  # noqa: E402
from tools.scenes import COLUMNS, ITEM_COLUMNS, ManifestError, read_item_floors, read_scenes  # noqa: E402
from tools import audio_samples  # noqa: E402


def test_scene_rejects_wrong_size():
    with tempfile.TemporaryDirectory() as directory:
        source = pathlib.Path(directory) / "bad.png"
        target = pathlib.Path(directory) / "bad.rgb555"
        Image.new("RGB", (10, 10)).save(source)
        try:
            convert(source, target)
        except ValueError:
            pass
        else:
            raise AssertionError("wrong-size art did not raise")


def test_rom_rejects_missing_header():
    with tempfile.TemporaryDirectory() as directory:
        path = pathlib.Path(directory) / "bad.gba"
        path.write_bytes(struct.pack("<I", 0))
        try:
            fix(path)
        except ValueError:
            pass
        else:
            raise AssertionError("a missing GBA header did not raise")


def test_encounters_rejects_empty_sprite():
    try:
        make_pose("empty", Image.new("RGBA", (10, 10), (0, 0, 0, 0)))
    except ValueError:
        pass
    else:
        raise AssertionError("an empty sprite did not raise")


def test_scenes_rejects_bad_rows():
    header = "\t".join(COLUMNS)
    bad_rows = {
        "duplicate": ["west\t\t\t\t\t\t\t", "west\t\t\t\t\t\t\t"],
        "partial floor": ["west\t\t\t\t63\t85\t\t"],
        "unknown flip": ["west\t\tvertical\t\t\t\t\t"],
    }
    for label, rows in bad_rows.items():
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "scenes.tsv"
            path.write_text("\n".join([header, *rows]) + "\n", encoding="utf-8")
            try:
                read_scenes(path)
            except ManifestError:
                pass
            else:
                raise AssertionError(f"a scene manifest with a {label} row did not raise")


def test_item_floors_reject_bad_rows():
    header = "\t".join(ITEM_COLUMNS)
    rows = read_scenes()
    for bad in ["nowhere\t2\t100\t0\t0", "canyon\t42\t2\t0\t0", "canyon\t2\t42\t\t", "canyon\t2\t42\t30\t60"]:
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "item-floors.tsv"
            path.write_text(f"{header}\n{bad}\n", encoding="utf-8")
            try:
                read_item_floors(rows, path)
            except ManifestError:
                pass
            else:
                raise AssertionError(f"item floor row {bad!r} did not raise")


def test_scene_manifest_sources_exist():
    for row in read_scenes():
        source = ROOT / "assets" / f"{row['source']}.png"
        assert source.is_file(), f"{row['name']}: missing {source}"


def test_audio_rejects_gaps_in_rom_order():
    with tempfile.TemporaryDirectory() as directory:
        path = pathlib.Path(directory) / "manifest.tsv"
        path.write_text("asset\trom_order\ntitle.pcm\t1\ncave.pcm\t3\n", encoding="utf-8")
        try:
            audio_samples.read_samples(path)
        except audio_samples.ManifestError:
            pass
        else:
            raise AssertionError("a gap in rom_order did not raise")


def test_audio_manifest_files_exist():
    for name in audio_samples.read_samples():
        path = ROOT / "assets" / "audio" / f"{name}.pcm"
        assert path.is_file(), f"missing {path}"


if __name__ == "__main__":
    test_scene_rejects_wrong_size()
    test_rom_rejects_missing_header()
    test_encounters_rejects_empty_sprite()
    test_scenes_rejects_bad_rows()
    test_item_floors_reject_bad_rows()
    test_scene_manifest_sources_exist()
    test_audio_rejects_gaps_in_rom_order()
    test_audio_manifest_files_exist()
    print("tool error-path tests passed.")
