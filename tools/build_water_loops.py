"""Build the moving water for the open dam, its base and each view of Aragain Falls.

Run from the repository root with Pillow installed. Each frame keeps the
scene's own pixels and only lightens or darkens them, in short bands that run
down the painted streaks. Pixels outside the water are left transparent, and
so are any that the two falls scenes (with and without the solid rainbow)
don't share, so one loop suits both.
"""
import math
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

FRAMES = 8
# The screen row of a scene's first row, by the scene's height.
SCENE_TOP = {102: 5, 76: 15}

LOOPS = {
    "dam_sluices": {
        "scenes": ["z1_dam_open"],
        "at": (124, 15), "size": (112, 50),
        "water": [[(15, 28), (17, 14), (29, 12), (28, 28)], [(34, 28), (37, 14), (47, 12), (46, 28)],
                  [(50, 28), (54, 14), (65, 11), (64, 28)], [(68, 28), (72, 13), (84, 10), (82, 28)],
                  [(85, 33), (92, 24), (104, 18), (103, 33)]],
        "length": 8, "gain": 0.12,
    },
    "dam_base_water": {
        "scenes": ["z1_dam_base"],
        "at": (0, 15), "size": (240, 76),
        "water": [[(68, 0), (92, 0), (110, 14), (128, 16), (142, 22), (146, 38), (128, 41), (84, 41), (82, 34)]],
        "length": 15, "gain": 0.11, "between_piers": True,
    },
    "falls_water": {
        "scenes": ["z1_falls_solid", "aragain_falls"],
        "at": (0, 15), "size": (96, 76),
        "water": [[(0, 17), (12, 16), (26, 19), (32, 24), (36, 37), (39, 56), (26, 70), (0, 69)]],
        "length": 16, "gain": 0.11,
    },
    "rainbow_falls": {
        "scenes": ["z1_rainbow_top"],
        "at": (0, 15), "size": (240, 76),
        "water": [[(103, 15), (155, 14), (152, 24), (149, 33), (140, 37), (128, 38), (118, 33), (110, 29), (101, 27)]],
        "length": 12, "gain": 0.11, "lean": (-.75, 0),
    },
    "canyon_falls": {
        "scenes": ["canyon"],
        "at": (0, 15), "size": (240, 76),
        "water": [[(33, 2), (50, 4), (60, 8), (65, 14), (69, 26), (74, 45), (66, 51), (48, 50),
                   (47, 46), (42, 32), (38, 28), (36, 8)]],
        "length": 14, "gain": 0.11,
    },
    "ledge_falls": {
        "scenes": ["z1_rocky_ledge"],
        "at": (0, 15), "size": (240, 76),
        "water": [[(187, 14), (203, 14), (201, 22), (199, 30), (194, 34), (188, 32)]],
        "length": 10, "gain": 0.08, "lean": (-.2, .2),
    },
}


def crop(scene, at, size):
    with Image.open(Path("assets") / f"{scene}.png") as image:
        left, top = at[0], at[1] - SCENE_TOP[image.height]
        return image.convert("RGB").crop((left, top, left + size[0], top + size[1]))


def flow_directions(name, art, water, size, lean):
    """Which way the water runs at each pixel: along the streaks painted there."""
    width, height = size
    if name == "dam_sluices":
        return {(x, y): (-.62, .78) if x < 85 else (-.55, .83)
                for y in range(height) for x in range(width) if water[x, y]}
    if name == "dam_base_water":  # The bays are steeper the farther along the dam they are.
        leans = [.38 - .25 * min(1, max(0, (x - 70) / 68)) for x in range(width)]
        return {(x, y): (leans[x] / math.hypot(leans[x], 1), 1 / math.hypot(leans[x], 1))
                for y in range(height) for x in range(width) if water[x, y]}
    grey = art.convert("L").filter(ImageFilter.GaussianBlur(.7)).load()
    slopes = {}
    for y in range(1, height - 1):
        for x in range(1, width - 1):
            if water[x, y]:
                gx, gy = grey[x + 1, y] - grey[x - 1, y], grey[x, y + 1] - grey[x, y - 1]
                slopes[x, y] = (gx * gx, gy * gy, gx * gy)
    flow = {}
    for y in range(height):
        for x in range(width):
            if not water[x, y]:
                continue
            near = [slopes.get((x + i, y + j), (0, 0, 0)) for i in range(-4, 5) for j in range(-4, 5)]
            xx, yy, xy = (sum(slope[k] for slope in near) for k in range(3))
            angle = .5 * math.atan2(2 * xy, xx - yy) + math.pi / 2
            dx, dy = math.cos(angle), math.sin(angle)
            if dy < 0:
                dx, dy = -dx, -dy
            dx = max(lean[0], min(dx, lean[1]))
            scale = math.hypot(dx, dy) or 1
            flow[x, y] = (dx / scale, dy / scale)
    return flow


def path_from_lip(flow, x, y):
    """How far down the fall a pixel is, and where its streak starts."""
    steps = 0
    while steps < 90:
        spot = (int(round(x)), int(round(y)))
        if spot not in flow:
            break
        dx, dy = flow[spot]
        x, y, steps = x - dx, y - dy, steps + 1
    return steps, x, y


def build(name, loop):
    size = width, height = loop["size"]
    art = crop(loop["scenes"][0], loop["at"], size)
    shared = art
    differs = Image.new("L", size)
    for other in loop["scenes"][1:]:
        for band in ImageChops.difference(shared, crop(other, loop["at"], size)).split():
            differs = ImageChops.lighter(differs, band)
    differs = differs.load()
    area = Image.new("L", size)
    for outline in loop["water"]:
        ImageDraw.Draw(area).polygon(outline, fill=255)
    water, edge = area.load(), area.filter(ImageFilter.GaussianBlur(1.5)).load()
    flow = flow_directions(name, art, water, size, loop.get("lean", (0, .75)))
    pixels, smooth = art.load(), art.filter(ImageFilter.GaussianBlur(1)).load()
    frames = [Image.new("RGBA", size) for _ in range(FRAMES)]
    for x, y in flow:
        blend = min(1, max(0, (edge[x, y] / 255 - .35) / .5))
        if loop.get("between_piers"):  # The mossy piers are greener than the water.
            red, _, blue = smooth[x, y]
            blend *= min(1, max(0, (blue - red - 8) / 20))
        if not blend or differs[x, y]:
            continue
        distance, lip_x, lip_y = path_from_lip(flow, x, y)
        streak = int(lip_x // 2) if name == "dam_sluices" else int((lip_x + lip_y * .6) // 2)
        for index, frame in enumerate(frames):
            place = (distance / loop["length"] - index / FRAMES + (streak * 37 % 11) / 11) % 1
            # A short bright head, with the darker water between one and the next.
            bright = 1 - place / .25 if place < .25 else (place - .8) / .2 if place > .8 else 0
            light = 1 + blend * loop["gain"] * (1.6 * bright - .42)
            if loop.get("between_piers"):  # Spray: long soft swells, uneven from one bay to the next.
                across = x - y * flow[x, y][0] / flow[x, y][1]
                sway = .34 * math.sin(across / 4.3) + .16 * math.sin(across / 2.1 + 1)
                swell = math.sin(2 * math.pi * (y / loop["length"] - index / FRAMES + sway))
                light = 1 + blend * loop["gain"] * swell
            frame.putpixel((x, y), (*(min(255, round(c * light)) for c in pixels[x, y]), 255))
    left, top, right, bottom = frames[0].getchannel("A").getbbox()
    sheet = Image.new("RGBA", (FRAMES * (right - left), bottom - top))
    for index, frame in enumerate(frames):
        sheet.paste(frame.crop((left, top, right, bottom)), (index * (right - left), 0))
    sheet.save(Path("assets/items") / f"{name}.png")
    print(name, "cell", right - left, "x", bottom - top, "at screen", loop["at"][0] + left, loop["at"][1] + top)


if __name__ == "__main__":
    for loop_name, settings in LOOPS.items():
        build(loop_name, settings)
