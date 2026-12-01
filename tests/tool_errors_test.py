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


if __name__ == "__main__":
    test_scene_rejects_wrong_size()
    test_rom_rejects_missing_header()
    test_encounters_rejects_empty_sprite()
    print("tool error-path tests passed.")
