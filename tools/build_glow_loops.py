"""Build the moving light, fire, leaks, steam, fog and moss from their scenes.

Run from the repository root with Pillow installed. Each frame keeps the
scene's own pixels and only lightens or darkens them. Pixels that never change
are left transparent. Only the Crystal Grotto's glints and the Maintenance
Room's droplets and rings are drawn here.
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


def steam(x, y, turn, art):
    """Light rising through the steam painted in the melted Ice Room's west tunnel."""
    if not (20 <= x <= 91 and 12 <= y <= 50):
        return 1
    color = art[x, y]
    bright = sum(color) / 3
    rock = steam_rock(x, y, art)
    if max(color) - min(color) > 34 or bright - rock < 5:
        return 1
    thick = min(1, (bright - rock - 5) / 14, (51 - y) / 4, (x - 19) / 4, (92 - x) / 4)
    lean = (x + 2.5 * math.sin((y + SCREEN_TOP) / 5)) / 19
    rise = wave((y + SCREEN_TOP) / 17 + turn + .35 * math.sin(lean * 2.1))
    return 1 + thick * (bright - rock) * .42 * rise / bright


def steam_rock(x, y, art, known={}):
    """How bright the rock behind the steam is, from the darker pixels nearby."""
    if (x, y) not in known:
        near = sorted(sum(art[i, j]) for j in range(max(0, y - 5), min(HEIGHT, y + 6)) for i in range(x - 9, x + 10, 2))
        known[x, y] = near[len(near) // 5] / 3
    return known[x, y]


def fog(x, y, turn, art):
    """Long soft swells drifting along the Foggy Room's strands."""
    if y < 26 or (y < 31 and x < 56):
        return 1  # the roof, and the land beyond the west opening
    red, green, blue = art[x, y]
    thick = max(0, min(1, (44 - red + blue) / 26)) * max(0, min(1, ((red + green + blue) / 3 - 50) / 30))
    if thick < .15:
        return 1
    drift = wave((x + 5 * math.sin(y / 7)) / 60 - turn + y / 31)
    return 1 + thick * (.13 * drift + .05 * wave((x - y) / 30 - turn + .4))


def clamp(value):
    return max(0, min(1, value))


def tunnel_mist(x, y, turn, art):
    """Mist drifting out of the Cool Room's west tunnel, and on past the bridge."""
    if y > 50:
        return 1
    red, green, blue = art[x, y]
    thick = clamp((blue - red - 8) / 26) * clamp(((red + green + blue) / 3 - 38) / 30)
    if thick < .1:
        return 1
    if x < 47:
        return 1 + .15 * thick * wave(math.hypot(x - 20, (y - 30) * 1.1) / 15 - turn)
    return 1 + .17 * thick * wave((x + 4 * math.sin(y / 5)) / 46 - turn + y / 40)


def seeping_mist(x, y, turn, art, middle, reach, most):
    """Thin mist curling out of a gap in the ruined wall and down over the path."""
    away = ((x - middle) / reach) ** 2 + ((y - 37) / 11) ** 2
    if away >= 1:
        return 1
    curl = (x - middle + 4 * math.sin(y / 3.2)) / 26 * (1 if x > middle else -1)
    swell = .5 + .5 * wave(curl + (y - 37) / 14 - turn)
    cover = most * (1 - away) * swell * (.55 + .45 * math.sin(y * .95 + x * .11))
    return tuple(c * (1 - cover) + mist * cover for c, mist in zip(art[x, y], (150, 168, 186)))


def barren_mist(x, y, turn, art):
    return seeping_mist(x, y, turn, art, 125, 25, .4)


def cliff_mist(x, y, turn, art):
    return seeping_mist(x, y, turn, art, 107, 19, .55)


def field_light(color, strength):
    """The spin field's pale blue light, laid over a scene pixel."""
    red, green, blue = color
    return (red + strength * (150 - .2 * red), green + strength * (190 - .2 * green), blue + strength * (255 - .1 * blue))


def field_arms(angle, turn, arms, tail):
    """Bright arms that turn with the field, each fading behind its head.

    The loop's last step meets its first, because the arms are a quarter turn
    apart and the loop turns them a quarter turn."""
    behind = (turn - angle * arms) % 1
    return max(0, 1 - behind / tail)


def carousel_field(x, y, turn, art):
    """Four arms of light turning around the Carousel Room's floor ring."""
    across, down = (x - 120) / 130, (y - 76) / 15.4
    reach = math.hypot(across, down)
    if down > 0 or not .72 <= reach <= 1.03:
        return 1
    edge = min(1, (reach - .72) / .06, (1.03 - reach) / .06)
    angle = math.atan2(across, -down) / (2 * math.pi)
    return field_light(art[x, y], .65 * edge * field_arms(angle, turn, 4, .6))


def low_room_floor(x, y, turn, art):
    """Four arms of light turning around the Low Room's floor."""
    across, down = (x - 112) / 165, (y - 95) / 32
    reach = math.hypot(across, down)
    if down > 0 or not .72 <= reach <= 1:
        return 1
    edge = min(1, (reach - .72) / .07, (1 - reach) / .07)
    behind = (turn - math.atan2(across, -down) / (2 * math.pi) * 4) % 1
    lit = behind / .05 if behind < .05 else max(0, 1 - (behind - .05) / .55)
    return field_light(art[x, y], .6 * edge * lit)


GEAR_TEETH, GEAR_X, GEAR_Y, GEAR_REACH = 12, 99.5, 29.75, 12.3


def low_room_gear(x, y, turn, art):
    """The Low Room's carved gear, turned one tooth over the loop."""
    across, down = x - GEAR_X, y - GEAR_Y
    if math.hypot(across, down) > GEAR_REACH:
        return 1
    angle = -2 * math.pi * turn / GEAR_TEETH
    from_x = GEAR_X + across * math.cos(angle) - down * math.sin(angle)
    from_y = GEAR_Y + across * math.sin(angle) + down * math.cos(angle)
    left, top = math.floor(from_x), math.floor(from_y)
    right, below = from_x - left, from_y - top
    color = [0, 0, 0]
    for dx, dy, weight in ((0, 0, (1 - right) * (1 - below)), (1, 0, right * (1 - below)),
                           (0, 1, (1 - right) * below), (1, 1, right * below)):
        for channel in range(3):
            color[channel] += art[left + dx, top + dy][channel] * weight
    return tuple(color)


# Each sheet's scene, the light on its pixels, its frames, and the areas its
# frames are cut into, so a large still middle isn't stored.
WHOLE = {"Glow": (0, 0, WIDTH, HEIGHT)}
THIRDS = {"Left": (0, 0, 80, HEIGHT), "Middle": (80, 0, 160, HEIGHT), "Right": (160, 0, WIDTH, HEIGHT)}
BRIDGE = {"Tunnel": (0, 0, 47, HEIGHT), "Left": (47, 0, 110, HEIGHT), "Right": (110, 0, WIDTH, HEIGHT)}
LOOPS = {
    "bank_curtain": ("bank_depository", curtain, STEPS, WHOLE),
    "pool_leak": ("z2_pool", full_pool, STEPS, WHOLE),
    "dry_pool_leak": ("z2_pool_dry", dry_pool, STEPS, WHOLE),
    "parapet_fire": ("z3_parapet", parapet, STEPS,
                     {"Pit": (0, 0, WIDTH, 45), "Left": (0, 45, 120, HEIGHT), "Right": (120, 45, WIDTH, HEIGHT)}),
    # The rooms with doors were painted once for each state, so each has its own.
    "marble_hall_fire": ("z3_marble_hall", marble_hall, STEPS, WHOLE),
    "marble_open_fire": ("z3_marble_hall_prison_open", marble_hall, STEPS, WHOLE),
    "ice_steam": ("z2_ice_melted", steam, STEPS, WHOLE),
    "room_fog": ("z3_foggy_room", fog, STEPS, WHOLE),
    "cool_mist": ("z2_cool_room", tunnel_mist, STEPS, BRIDGE),
    "barren_mist": ("z3_barren_area", barren_mist, STEPS, WHOLE),
    "cliff_mist": ("cliff_top", cliff_mist, STEPS, WHOLE),
    # The Zork II spin field, in whichever room the Machine Room sends it.
    "carousel_field": ("carousel", carousel_field, STEPS, THIRDS),
    # The Low Room's gear turns while the field turns the Carousel Room; its
    # floor turns once the field is sent there.
    "low_room_gear": ("z2_low_room", low_room_gear, STEPS, WHOLE),
    "low_room_floor": ("z2_low_room", low_room_floor, STEPS, THIRDS),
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
            colors = []
            for turn in turns:
                lit = light(x, y, turn, art)  # how much brighter, or the color itself
                color = lit if isinstance(lit, tuple) else [c * lit for c in art[x, y]]
                colors.append(tuple(max(0, min(255, round(c))) for c in color))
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


# The splash where the leak lands: each droplet's place from the jet's middle and the water's surface.
DROPLETS = [(3, -7), (7, -7), (-4, -6), (5, -6), (7, -6), (4, -5), (-7, -4), (-4, -3), (6, -2)]


def build_pipe_leak():
    """The Maintenance Room's jet at each flood level, and the splash that rises with the water."""
    levels, middle, left, width, first = 11, 188, 184, 9, 52
    manifest = json.loads(Path("assets/items/frames.json").read_text())["maintenance_flood"]["cells"]
    with Image.open("assets/items/maintenance_flood.png") as image:
        flood = image.convert("RGBA")
    surface = [89 - 3 * (level + 1) for level in range(levels)]
    rows = [surface[level] + 4 - first for level in range(levels)]
    sheet, cells, top = Image.new("RGBA", (STEPS * width, sum(rows))), [], 0
    for level, height in enumerate(rows):
        source = manifest[level]
        across, down = source["x"], source["y"] - source["screen"][1]
        for x, y in DROPLETS:  # The still droplets give way to the moving ones.
            flood.putpixel((across + middle + x, down + surface[level] + y), (0, 0, 0, 0))
        for step in range(STEPS):
            for y in range(height):
                for x in range(width):
                    color = flood.getpixel((across + left + x, down + first + y))
                    red, green, blue, solid = color
                    if not solid or green < red or blue < red - 8 or red + green + blue <= 300:
                        continue
                    place = ((first + y) / 9 - step / STEPS + ((left + x) * 37 % 11) / 30) % 1
                    light = 1.17 - .17 * place / .35 if place < .35 else .93
                    sheet.putpixel((step * width + x, top + y), (*(min(255, round(c * light)) for c in color[:3]), 255))
            cells.append({"pose": f"Level{level + 1}Step{step}", "x": step * width, "y": top, "width": width,
                          "height": height, "screen": [left, first]})
        top += height
    flood.save("assets/items/maintenance_flood.png")
    save("pipe_leak", sheet, cells)

    # Drawn for the highest level with a jet. The game moves it down to the others.
    reach, above, below = 20, 12, 10
    sheet, cells = Image.new("RGBA", (STEPS * (2 * reach + 1), above + below)), []
    for step in range(STEPS):
        across = step * (2 * reach + 1)
        for y in range(below):
            for x in range(-reach, reach + 1):
                if abs(x) <= 4 and y < 4:
                    continue  # the jet
                distance = math.hypot(x / 2.4, (y - 2) * 1.1)
                strength = 0
                for start in (0, .5):
                    age = (step / STEPS + start) % 1
                    strength += max(0, 1 - abs(distance - age * 8 - 1) / .7) * (1 - age)
                if strength > .1:
                    sheet.putpixel((across + reach + x, above + y), (190, 224, 218, round(255 * .24 * min(1, strength))))
        for index, (x, y) in enumerate(DROPLETS):
            age = (step / STEPS + (index * 5 % 8) / 8) % 1
            x += round((age - .4) * (1.6 if x > 0 else -1.6))
            y += round(3 - 13.2 * age * (1 - age))
            if -above <= y < 0:
                sheet.putpixel((across + reach + x, above + y), (188, 222, 214, 255))
        cells.append({"pose": f"Step{step}", "x": across, "y": 0, "width": 2 * reach + 1, "height": above + below,
                      "soft": True, "screen": [middle - reach, surface[-1] - above]})
    save("pipe_splash", sheet, cells)


def open_moss(red, green, blue):
    return clamp((green - red - 30) / 40) * clamp((green - 75) / 45)


def hanging_moss(red, green, blue):
    return clamp((green - red - 4) / 22) * clamp((green - blue + 6) / 18) * clamp((green - 62) / 40)


def roof_moss(red, green, blue):
    return clamp((min(red, green) - blue - 22) / 28) * clamp((green - 58) / 40)


def torchlight(red, green, blue):
    return clamp((red - blue - 18) / 45)


# Light the game fades in and out: its scene, its color, and how strongly it
# glows at a place there. The hedges, topiary animals and gazebo are the same
# colors as the moss.
PULSES = {
    "Cavern": ("great_cavern", open_moss, lambda x, y: 1),
    "Grotto": ("z3_crystal_grotto", open_moss, lambda x, y: 1),
    "Tunnel": ("z2_narrow_tunnel", hanging_moss, lambda x, y: 70 <= x <= 178 and clamp(1.1 - y / 24)),
    "Topiary": ("z2_topiary", hanging_moss,
                lambda x, y: y <= 11 and x > 40 and not 60 <= x <= 106 and not (166 <= x <= 200 and y >= 5)),
    "TopiaryMoved": ("z2_topiary_moved", hanging_moss,
                     lambda x, y: 1.7 * (y <= 12 and not (54 <= x <= 98 and y >= 5) and not (148 <= x <= 168 and y >= 8))),
    "TopiaryClosing": ("z2_topiary_closing", hanging_moss,
                       lambda x, y: 1.7 * (y <= 12 and not (54 <= x <= 100 and y >= 5) and not (148 <= x <= 168 and y >= 8))),
    "Garden": ("z2_formal_garden", roof_moss,
               lambda x, y: y <= 16 and not 128 <= x <= 156 and not 196 <= x <= 228 and not (x <= 44 and y >= 6)),
    "GardenNorth": ("z2_garden_north", roof_moss,
                    lambda x, y: x < 180 and y <= (9 + x * .09 if x < 92 else 17 if x < 150 else 14)),
    "Torchlight": ("engravings_open", torchlight, lambda x, y: 1.7 if 113 <= x <= 139 and 26 <= y <= 52 else 0),
}


def build_machine_tubes():
    """The Machine Room's two glowing tubes: each one dark, and lit in four flickers.

    The game lights the left tube while the spin field turns the Carousel Room
    and the right one once it is sent to the Low Room, and darkens the other."""
    art = visible("robot_machine").load()
    tubes = {"Left": (173, 0, 184, 16), "Right": (184, 0, 195, 16)}
    flicker = [1, 1.06, 1.16, 1.1]
    sheet, cells, across = Image.new("RGBA", (5 * 11 * 2, 16)), [], 0
    for tube, (left, top, right, bottom) in tubes.items():
        width, height = right - left, bottom - top
        looks = [("Off", .3)] + [(f"On{step}", gain) for step, gain in enumerate(flicker)]
        for pose, gain in looks:
            frame = Image.new("RGBA", (width, height))
            for y in range(height):
                for x in range(width):
                    red, green, blue = art[left + x, top + y]
                    if red - blue <= 50 or gain == 1:
                        continue
                    lit = [c * gain for c in (red, green, blue)]
                    if gain < 1:  # the glass of an unlit tube keeps a little of the room's light
                        lit = [lit[0] + 8, lit[1] + 10, lit[2] + 16]
                    frame.putpixel((x, y), (*(max(0, min(255, round(c))) for c in lit), 255))
            sheet.paste(frame, (across, 0))
            cells.append({"pose": f"{tube}{pose}", "x": across, "y": 0, "width": width, "height": height,
                          "screen": [left, top + SCREEN_TOP]})
            across += width
    save("machine_tubes", sheet.crop((0, 0, across, 16)), cells)


def build_pulses():
    """Each light at its brightest, for the game to fade in and out over its scene."""
    lit = []
    for pose, (scene, color, place) in PULSES.items():
        art = visible(scene).load()
        layer = Image.new("RGBA", (WIDTH, HEIGHT))
        for y in range(HEIGHT):
            for x in range(WIDTH):
                glow = color(*art[x, y]) * place(x, y)
                if glow >= .1:
                    layer.putpixel((x, y), (*(min(255, round(c * (1 + .32 * glow))) for c in art[x, y]), 255))
        left, top, right, bottom = layer.getchannel("A").getbbox()
        lit.append((pose, left, top, layer.crop((left, top, right, bottom))))
    sheet, cells, row = Image.new("RGBA", (WIDTH, sum(part[3].height for part in lit))), [], 0
    for pose, left, top, layer in lit:
        sheet.paste(layer, (0, row))
        cells.append({"pose": pose, "x": 0, "y": row, "width": layer.width, "height": layer.height,
                      "screen": [left, top + SCREEN_TOP]})
        row += layer.height
    save("room_glow", sheet, cells)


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
    build_pipe_leak()
    build_pulses()
    build_machine_tubes()
