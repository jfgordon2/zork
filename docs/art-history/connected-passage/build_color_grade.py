"""Rebuild the muted brown versions from the preserved full-size sources."""

import argparse
import colorsys
import json
from pathlib import Path

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parent
ASSETS = ROOT.parents[2] / "assets"


def ramp(value, low, high):
    return max(0, min(1, (value - low) / (high - low)))


def muted_brown(image):
    """Reduce the orange cast in stone while retaining value and cool colors."""
    pixels = []
    for rgb in image.convert("RGB").getdata():
        h, s, v = colorsys.rgb_to_hsv(*(c / 255 for c in rgb))
        h *= 360
        # Protect red indicators, green moss, blue scenery and bright torch cores.
        weight = ramp(h, 10, 17) * (1 - ramp(h, 37, 50)) * ramp(s, .35, .68)
        weight *= 1 - .55 * ramp(v, .82, 1)
        h = (h + (24 - h) * .40 * weight) / 360
        s *= 1 - .30 * weight
        pixels.append(tuple(round(c * 255) for c in colorsys.hsv_to_rgb(h, s, v)))
    result = Image.new("RGB", image.size)
    result.putdata(pixels)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="verify production images without writing")
    args = parser.parse_args()
    entries = json.loads((ROOT / "manifest.json").read_text())
    for entry in entries:
        if entry.get("color_grade") != "muted-brown":
            continue
        with Image.open(ROOT / entry["source"]) as source:
            image = muted_brown(source.convert("RGB").resize((240, 76), Image.Resampling.LANCZOS))
        target = ASSETS / (entry["asset"] + ".png")
        if args.check:
            with Image.open(target) as current:
                if current.size != image.size or ImageChops.difference(current.convert("RGB"), image).getbbox():
                    raise SystemExit(f"Color grade differs: {target}")
        else:
            image.save(target)
        print(entry["asset"])


if __name__ == "__main__":
    main()
