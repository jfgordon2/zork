"""Rebuild the open Engravings Room using the preserved doorway proposal."""

import argparse
from pathlib import Path

from PIL import Image, ImageChops

from build_color_grade import muted_brown

ROOT = Path(__file__).resolve().parent
ASSET = ROOT.parents[2] / "assets" / "engravings_open.png"


def native(source):
    with Image.open(ROOT / "sources" / source) as image:
        return image.convert("RGB").resize((240, 76), Image.Resampling.LANCZOS)


def build():
    # Keep the closed room's architecture fixed outside the selected doorway.
    room = native("172.png")
    opened = native("172-open.png")
    doorway = (109, 22, 142, 56)
    room.paste(opened.crop(doorway), doorway)
    return muted_brown(room)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    result = build()
    if args.check:
        with Image.open(ASSET) as current:
            if current.size != result.size or ImageChops.difference(current.convert("RGB"), result).getbbox():
                raise SystemExit(f"Color grade differs: {ASSET}")
    else:
        result.save(ASSET)
