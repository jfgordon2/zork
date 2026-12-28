import json
from pathlib import Path
import sys

from PIL import Image


ALPHA_CUTOFF = 112


def make_pose(name, image, trim=True, loop=()):
    alpha = image.getchannel("A").point(lambda value: 255 if value >= ALPHA_CUTOFF else 0)
    bounds = alpha.getbbox()
    if bounds is None:
        raise ValueError(f"{name} is empty")
    # A cell marked "trim": false keeps its transparent margins, for sprites
    # whose placement was tuned to their full frame.
    if trim:
        image = image.crop(bounds)
    frames = []
    for number, frame in enumerate(loop, 1):
        # A moving frame may stand taller than the sprite's own pose; it is
        # drawn over the same bottom edge, so the item's bounds stay put.
        if frame.width != image.width:
            raise ValueError(f"{name} frame {number} is not as wide as its pose")
        frames.append(make_pose(f"{name}Move{number}", frame, trim=False))
    rows = []
    for y in range(image.height):
        pixels = image.crop((0, y, image.width, y + 1)).getdata()
        colors = [
            0x8000 | (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)
            if a >= ALPHA_CUTOFF else 0
            for r, g, b, a in pixels
        ]
        rows.append("    " + ", ".join(f"0x{color:04x}" for color in colors) + ",")
    lines = [f"static const Color {name}Pixels[] = {{", *rows, "};"]
    if frames:
        names = ", ".join(f"&{name}Move{number}" for number in range(1, len(frames) + 1))
        lines += [*frames, f"static const SceneSprite *const {name}Loop[SPRITE_LOOP - 1] = {{{names}}};"]
    return "\n".join([
        *lines,
        f"static const SceneSprite {name} = "
        f"{{{image.width}, {image.height}, {name}Pixels, {name + 'Loop' if frames else 'NULL'}}};",
    ])


def make_film(name, image, at, soft):
    """A layer with a fixed place in the scene: `at` is its corner on the screen.

    A soft layer blends into the scene. Its sheet stores each pixel's strength,
    1 to 16, as the alpha value 15 * strength + 15.
    """
    rows, strengths = [], []
    for y in range(image.height):
        pixels = list(image.crop((0, y, image.width, y + 1)).getdata())
        rows.append("    " + ", ".join(
            f"0x{0x8000 | (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10):04x}"
            if (a if soft else a >= ALPHA_CUTOFF) else "0"
            for r, g, b, a in pixels) + ",")
        strengths.append("    " + ", ".join(str(max(1, (a - 15 + 7) // 15) if a else 0) for *_, a in pixels) + ",")
    lines = [f"static const Color {name}Pixels[] = {{", *rows, "};"]
    if soft:
        lines += [f"static const uint8_t {name}Strength[] = {{", *strengths, "};"]
    return "\n".join([
        *lines,
        f"static const SceneFilm {name} = {{{at[0]}, {at[1]}, {image.width}, {image.height}, "
        f"{name}Pixels, {name + 'Strength' if soft else 'NULL'}}};",
    ])


def compile_art(manifest, output):
    poses = []
    frames = json.loads(manifest.read_text())
    for key, sprite in frames.items():
        with Image.open(manifest.with_name(f"{key}.png")) as sheet:
            cells = {cell["pose"]: cell for cell in sprite["cells"]}
            moving = {pose for cell in cells.values() for pose in cell.get("loop", ())}
            for index, cell in enumerate(sprite["cells"]):
                if cell["pose"] in moving:
                    continue  # built with the pose it belongs to
                # Derived sprites have fixed names, so build them from the first pose only;
                # a second pose would otherwise emit duplicate C symbols.
                first = index == 0
                x, y, w, h = (cell[name] for name in ("x", "y", "width", "height"))
                if x < 0 or y < 0 or w < 1 or h < 1 or x + w > sheet.width or y + h > sheet.height:
                    raise ValueError(f"{key} {cell['pose']} falls outside the sheet")
                pose = sheet.crop((x, y, x + w, y + h)).convert("RGBA")
                name = "Art" + "".join(part.capitalize() for part in key.split("_")) + cell["pose"]
                if "screen" in cell:
                    poses.append(make_film(name, pose, cell["screen"], cell.get("soft", False)))
                    continue
                if first and key in ("teapot", "newspaper", "matchbook", "place_mat", "letter_opener"):
                    # The new gazebo table is in the middle distance; ground drops retain full scale.
                    table = pose.resize((max(1, pose.width // 2), max(1, pose.height // 2)), Image.Resampling.LANCZOS)
                    table_name = "Art" + "".join(part.capitalize() for part in key.split("_")) + "Table"
                    poses.append(make_pose(table_name, table))
                if first and key == "collar":
                    # Pillow's LANCZOS gives this downscale different pixels from
                    # one version to the next, so the worn collar is checked in
                    # already resized (by Pillow 9.4, as the release build does).
                    with Image.open(manifest.with_name("collar_worn.png")) as worn:
                        poses.append(make_pose("ArtCollarWorn", worn.convert("RGBA")))
                if first and key == "crown":
                    poses.append(make_pose("ArtCrownSafe", pose.resize((16, 11), Image.Resampling.LANCZOS)))
                if first and key == "pile_bodies":
                    # The same remains appear through the Hades gate at a
                    # distance and larger in the Land of the Dead.
                    poses.append(make_pose(
                        "ArtPileBodiesDistant",
                        pose.resize((28, 13), Image.Resampling.LANCZOS),
                    ))
                if key == "leaflet" and cell["pose"] == "Folded":
                    poses.append(make_pose("ArtCardSafe", pose.resize((8, 5), Image.Resampling.LANCZOS)))
                if first and key == "unicorn":
                    garden = pose.resize((47, 35), Image.Resampling.LANCZOS)
                    poses.append(make_pose("ArtUnicornGarden", garden))
                if key in ("banker", "volcano_gnome"):
                    pose = pose.resize((34, 35), Image.Resampling.LANCZOS)
                if key == "cliff_man" and cell["pose"] == "Encounter":
                    # The clearing is viewed from farther back than a normal encounter.
                    poses.append(make_pose("ArtCliffManAtTop", pose.resize((28, 29), Image.Resampling.LANCZOS)))
                if key == "chest" and cell["pose"] in ("Closed", "Open"):
                    size = (20, 16) if cell["pose"] == "Closed" else (17, 16)
                    poses.append(make_pose(name.replace("Chest", "ChestCliff"), pose.resize(size, Image.Resampling.LANCZOS)))
                if key == "cerberus":
                    pose = pose.resize((91, 56), Image.Resampling.LANCZOS)
                if key == "sailor":
                    # The ship is still offshore when the sailor is visible.
                    pose = pose.resize((11, 12), Image.Resampling.LANCZOS)
                loop = [sheet.crop((c["x"], c["y"], c["x"] + c["width"], c["y"] + c["height"])).convert("RGBA")
                        for c in map(cells.get, cell.get("loop", ()))]
                poses.append(make_pose(name, pose, cell.get("trim", True), loop))
    output.write_text("\n\n".join(["/* Generated by tools/encounters.py. */", *poses]) + "\n")


if __name__ == "__main__":
    compile_art(*map(Path, sys.argv[1:]))
