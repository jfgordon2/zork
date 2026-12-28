"""Build the moving light, fire and leaks for six rooms from their scenes.

Run from the repository root with Pillow installed. Each frame keeps the
scene's own pixels and only lightens or darkens them. Pixels that never change
are left transparent. The Crystal Grotto's glints are the one new drawing:
small soft crosses.
"""
import json
import math
import re
from pathlib import Path

from PIL import Image

STEPS = 8
BRIGHTNESSES = 5
WIDTH, HEIGHT, SCREEN_TOP = 240, 76, 15  # the visible art, and its first screen row


def wave(turns):
    return math.sin(2 * math.pi * turns)


def visible(scene):
    with Image.open(Path("assets") / f"{scene}.png") as image:
        art = image.convert("RGB")
    return art.crop((0, 10, WIDTH, 10 + HEIGHT)) if art.height == 102 else art


def curtain(x, y, turn, art):
    """Soft bands drifting across the depository's curtain, behind the cube."""
    if not (78 <= x <= 161 and 11 <= y <= 49) or (y >= 32 and x <= 108) or art[x, y][1] < 70:
        return 1
    if y < 16 and not 82 <= x <= 157:
        return 1
    edge = min(1, (x - 77) / 6, (162 - x) / 6)
    sway = 1.6 * math.sin(y / 9)
    return 1 + edge * (.09 * wave((x + sway) / 42 - turn) + .05 * wave((x - sway) / 21 + turn + .3))


def leak(x, y, turn, art, floor):
    if 126 <= x <= 128 and y < floor:
        around = (sum(art[124, y]) + sum(art[130, y])) / 6
        if sum(art[x, y]) / 3 - around < 8:
            return 1
        place = (y / 20 - turn) % 1
        return 1 + (.42 * (1 - place / .25) if place < .25 else -.12)
    return 1


def full_pool(x, y, turn, art):
    """The leak, and faint rings spreading over the pool from where it lands."""
    if y < 50 or abs(x - 127) <= 1 or ((x - 123) / 79) ** 2 + ((y - 60) / 14) ** 2 >= 1:
        return leak(x, y, turn, art, 50)
    distance = math.hypot((x - 127) / 2.6, y - 50)
    rings = [((turn + start) % 1) * 15 + 1 for start in (0, .5)]
    return 1 + .2 * sum(max(0, 1 - abs(distance - ring) / .8) * max(0, 1 - ring / 16) for ring in rings)


def dry_pool(x, y, turn, art):
    return leak(x, y, turn, art, 58)


def heat(color):
    red, _, blue = color
    return max(0, min(1, (red - blue - 70) / 90)) * max(0, min(1, (red - 110) / 70))


def fire(x, y, turn, art, gain, length):
    """A slow glow climbing through the painted flames."""
    lean = (x + 3 * math.sin(y / 6)) / 11
    climb = wave(y / length + turn + .31 * math.sin(lean * 2.1) + .23 * math.sin(lean * 5.3))
    return 1 + heat(art[x, y]) * gain * (climb + .3 * wave(y / length * 2 + turn + lean * .4))


def parapet(x, y, turn, art):
    if ((x - 120) / 51) ** 2 + ((y - 53) / 20.5) ** 2 < 1:
        return 1  # the dial
    falls = (30 <= x <= 39 and 31 <= y <= 43) or (50 <= x <= 59 and 19 <= y <= 42) or (183 <= x <= 189 and 29 <= y <= 43)
    if falls and heat(art[x, y]) > .2:
        place = (y / 12 - turn + ((x * 37) % 11) / 40) % 1
        return 1 + (.17 * (1 - place / .35) if place < .35 else -.05)
    slope = (y - 51) * .75  # the sides of the dial's pedestal
    if y < 43 or (51 <= y <= 67 and not 69 - slope < x < 171 + slope):
        return fire(x, y, turn, art, .09, 26)
    return 1


def marble_hall(x, y, turn, art):
    arch = y >= 17 or ((x - 140.5) / 50.5) ** 2 + ((y - 17) / 18.5) ** 2 < 1
    if 90 <= x <= 191 and (34 <= y <= 40 or (y <= 29 and arch)):
        return fire(x, y, turn, art, .12, 20)
    return 1


def crack(x, y, turn, art):
    if not (188 <= x <= 209 and 2 <= y <= 63):
        return 1
    red, green, _ = art[x, y]
    return 1 + max(0, min(1, (red - green - 60) / 70)) * (.13 * (2 * turn - 1) - .05)


# Each sheet's scene, the light on its pixels, its frames, and the areas its
# frames are cut into, so a large still middle isn't stored.
WHOLE = {"Glow": (0, 0, WIDTH, HEIGHT)}
LOOPS = {
    "bank_curtain": ("bank_depository", curtain, STEPS, WHOLE),
    "pool_leak": ("z2_pool", full_pool, STEPS, WHOLE),
    "dry_pool_leak": ("z2_pool_dry", dry_pool, STEPS, WHOLE),
    "parapet_fire": ("z3_parapet", parapet, STEPS,
                     {"Pit": (0, 0, WIDTH, 45), "Left": (0, 45, 120, HEIGHT), "Right": (120, 45, WIDTH, HEIGHT)}),
    # The rooms with doors were painted once for each state, so each has its own.
    "marble_hall_fire": ("z3_marble_hall", marble_hall, STEPS, WHOLE),
    "marble_open_fire": ("z3_marble_hall_prison_open", marble_hall, STEPS, WHOLE),
    # Dimmest to brightest; the game plays them up and back down.
    "dreary_crack": ("z2_dreary_room", crack, BRIGHTNESSES, WHOLE),
    "dreary_open_crack": ("z2_dreary_open", crack, BRIGHTNESSES, WHOLE),
}


def build(name, scene, light, count, areas):
    art = visible(scene).load()
    frames = [Image.new("RGBA", (WIDTH, HEIGHT)) for _ in range(count)]
    turns = [step / (count - 1 if light is crack else count) for step in range(count)]
    for y in range(HEIGHT):
        for x in range(WIDTH):
            colors = [tuple(max(0, min(255, round(c * light(x, y, turn, art)))) for c in art[x, y]) for turn in turns]
            if len(set(colors)) == 1:
                continue
            for frame, color in zip(frames, colors):
                frame.putpixel((x, y), (*color, 255))
    parts = []
    for area, box in areas.items():
        cut = [frame.crop(box) for frame in frames]
        inner = cut[0].getchannel("A").getbbox()
        parts.append((area, box[0] + inner[0], box[1] + inner[1], [frame.crop(inner) for frame in cut]))
    sheet = Image.new("RGBA", (max(count * part[3][0].width for part in parts), sum(part[3][0].height for part in parts)))
    cells, top = [], 0
    for area, left, row, cut in parts:
        for step, frame in enumerate(cut):
            sheet.paste(frame, (step * frame.width, top))
            cells.append({"pose": f"{area}{step}", "x": step * frame.width, "y": top, "width": frame.width,
                          "height": frame.height, "screen": [left, row + SCREEN_TOP]})
        top += cut[0].height
    save(name, sheet, cells)


def build_glints():
    """Two sizes of glint, each growing and fading over four frames."""
    sheet, cells = Image.new("RGBA", (40, 5)), []
    for index, (pose, reach) in enumerate((("Small", 1), ("Large", 2))):
        for step, bright in enumerate((.45, .95, .6, .25)):
            left = (index * 4 + step) * 5
            for y in range(5):
                for x in range(5):
                    away = abs(x - 2) + abs(y - 2)
                    if (x != 2 and y != 2) or away > reach:
                        continue
                    sheet.putpixel((left + x, y), (255, 250, 238, round(255 * bright * (1, .55, .25)[away])))
            # The game moves these to each crystal.
            cells.append({"pose": f"{pose}{step}", "x": left, "y": 0, "width": 5, "height": 5,
                          "soft": True, "screen": [0, SCREEN_TOP]})
    save("crystal_glint", sheet, cells)


def save(name, sheet, cells):
    """Write the sheet, and its cells for assets/items/frames.json."""
    sheet.save(Path("assets/items") / f"{name}.png")
    manifest = Path("assets/items/frames.json")
    text = manifest.read_text()
    entry = f'  "{name}": {{\n    "cells": [\n'
    entry += ",\n".join("      " + json.dumps(cell) for cell in cells) + "\n    ]\n  }"
    old = re.search(rf'  "{name}": {{\n.*?\n  }}', text, re.S)
    text = text.replace(old.group(), entry) if old else text.rstrip()[:-2] + ",\n" + entry + "\n}\n"
    json.loads(text)
    manifest.write_text(text)
    print(name, sheet.size, sum(cell["width"] * cell["height"] * 2 for cell in cells) // 1024, "KB")


if __name__ == "__main__":
    for loop_name, loop in LOOPS.items():
        build(loop_name, *loop)
    build_glints()
