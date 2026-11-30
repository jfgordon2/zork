#!/usr/bin/env python3
"""Focused tests for tools/item_import.py."""

import json
import pathlib
import sys
import tempfile

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))

from tools.item_import import import_sprite  # noqa: E402


def opaque_image():
    image = Image.new("RGBA", (20, 20), (0, 0, 0, 0))
    image.putpixel((10, 10), (255, 0, 0, 255))
    return image


def test_missing_sheet_keeps_existing_poses():
    with tempfile.TemporaryDirectory() as directory:
        assets = pathlib.Path(directory) / "assets"
        (assets / "items").mkdir(parents=True)
        manifest = assets / "items" / "frames.json"
        original = {"thing": {"cells": [
            {"pose": "old", "x": 0, "y": 0, "width": 10, "height": 10}
        ]}}
        manifest.write_text(json.dumps(original), encoding="utf-8")
        try:
            import_sprite(opaque_image(), assets, "thing", "new", 10, 10)
        except ValueError:
            pass
        else:
            raise AssertionError("a missing sheet did not raise")
        assert json.loads(manifest.read_text(encoding="utf-8")) == original


if __name__ == "__main__":
    test_missing_sheet_keeps_existing_poses()
    print("item_import tests passed.")
