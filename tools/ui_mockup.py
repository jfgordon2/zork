#!/usr/bin/env python3
"""Render crisp GBA UI mockups using the cartridge's current font and palette.

Example:
    python3 tools/ui_mockup.py achievements --out /tmp/zork-ui-mocks

The output directory is explicit so generated previews do not clutter the repo.
This module can also be imported to compose future 240x160 screens with the
same primitives used in the achievement preview.
"""

import argparse
import re
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


REPO = Path(__file__).resolve().parents[1]
WIDTH, HEIGHT = 240, 160


def gba_color(red, green, blue):
    """Quantize a source RGB color to the GBA's 5-bit channel palette."""
    q = lambda value: ((value >> 3) << 3) | ((value >> 3) >> 2)
    return q(red), q(green), q(blue)


def read_palette():
    source = (REPO / "src/ui/theme.h").read_text()
    names = ("BLACK", "INK", "PANEL", "LINE", "GOLD", "PAPER",
             "FOCUS_TEXT", "DIM", "BACK", "CURSOR_FILL")
    palette = {}
    for name in names:
        match = re.search(
            rf"^#define\s+UI_{name}\s+RGB\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)",
            source,
            re.MULTILINE,
        )
        if not match:
            raise ValueError(f"could not find UI_{name} RGB color in src/ui/theme.h")
        palette[name] = gba_color(*(int(value) for value in match.groups()))
    return palette


def read_glyphs():
    source = (REPO / "src/font.c").read_text()
    glyphs = {}
    pattern = r"\['((?:\\.|[^'])+)'\]\s*=\s*\{(\d+),\s*\{([\d,\s]*)\}\}"
    for match in re.finditer(pattern, source):
        char = match.group(1)
        if char.startswith("\\"):
            char = char[1:]
        rows = [int(value) for value in match.group(3).split(",") if value.strip()]
        rows += [0] * max(0, 7 - len(rows))
        glyphs[char] = (int(match.group(2)), rows[:7])
    if not glyphs:
        raise ValueError("could not find the cartridge glyph table in src/font.c")
    return glyphs


PALETTE = read_palette()
GLYPHS = read_glyphs()
BLACK = PALETTE["BLACK"]
INK = PALETTE["INK"]
PANEL = PALETTE["PANEL"]
LINE = PALETTE["LINE"]
GOLD = PALETTE["GOLD"]
PAPER = PALETTE["PAPER"]
FOCUS_TEXT = PALETTE["FOCUS_TEXT"]
DIM = PALETTE["DIM"]
BACK = PALETTE["BACK"]
SELECT_BG = PALETTE["CURSOR_FILL"]


def label_width(text):
    width = sum(GLYPHS.get(char, GLYPHS["?"])[0] + 1 for char in text)
    return width - 1 if width else 0


class Screen:
    """A 240x160 logical framebuffer with game-matching pixel primitives."""

    def __init__(self, base=None):
        if base:
            self.image = Image.open(base).convert("RGB")
            if self.image.size != (WIDTH, HEIGHT):
                raise ValueError(f"base image must be {WIDTH}x{HEIGHT} pixels")
        else:
            self.image = Image.new("RGB", (WIDTH, HEIGHT), INK)
        self.pixels = self.image.load()

    def pixel(self, x, y, color):
        if 0 <= x < WIDTH and 0 <= y < HEIGHT:
            self.pixels[x, y] = color

    def fill(self, x, y, width, height, color):
        for yy in range(y, y + height):
            for xx in range(x, x + width):
                self.pixel(xx, yy, color)

    def box(self, x, y, width, height, background, edge):
        self.fill(x + 1, y, width - 2, height, background)
        self.fill(x, y + 1, width, height - 2, background)
        self.fill(x + 1, y, width - 2, 1, edge)
        self.fill(x + 1, y + height - 1, width - 2, 1, edge)
        self.fill(x, y + 1, 1, height - 2, edge)
        self.fill(x + width - 1, y + 1, 1, height - 2, edge)

    def label(self, x, y, text, color):
        for char in text:
            width, rows = GLYPHS.get(char, GLYPHS["?"])
            for row, bits in enumerate(rows):
                for column in range(width):
                    if bits & (1 << column):
                        self.pixel(x + column, y + row, color)
            x += width + 1
        return x

    def paragraph(self, x, y, width, lines, text, color):
        words = text.split(" ")
        line = ""
        drawn = 0
        for word in words:
            candidate = (line + " " + word).strip()
            if label_width(candidate) > width and line:
                self.label(x, y + drawn * 10, line, color)
                drawn += 1
                line = word
                if drawn >= lines:
                    return drawn
            else:
                line = candidate
        if line and drawn < lines:
            self.label(x, y + drawn * 10, line, color)
            drawn += 1
        return drawn

    def selected_row(self, x, y, width, height):
        self.fill(x, y, width, height, SELECT_BG)
        self.fill(x, y + 2, 2, height - 4, GOLD)

    def tick(self, x=6, y=4):
        self.fill(x, y, 2, 7, GOLD)

    def header(self, title, right=None, title_color=PAPER, right_color=DIM):
        self.fill(0, 0, WIDTH, 15, INK)
        self.fill(0, 14, WIDTH, 1, LINE)
        self.tick()
        self.label(12, 4, title, title_color)
        if right:
            self.label(233 - label_width(right), 4, right, right_color)

    def badge(self, x, y, text, ink=GOLD):
        width = label_width(text) + 6
        self.box(x, y, width, 11, PANEL, LINE)
        self.label(x + 3, y + 2, text, ink)
        return width

    def save(self, path, scale=4):
        target = Path(path)
        target.parent.mkdir(parents=True, exist_ok=True)
        self.image.resize((WIDTH * scale, HEIGHT * scale), Image.Resampling.NEAREST).save(target)


STAR = ["..#..", "..#..", "#####", ".###.", ".#.#.", "#...#", "....."]


def icon(screen, x, y, rows, color):
    for row, pattern in enumerate(rows):
        for column, pixel in enumerate(pattern):
            if pixel == "#":
                screen.pixel(x + column, y + row, color)


def chevron(screen, x, y, direction, ink):
    screen.box(x, y, 11, 11, PANEL, LINE)
    center_x, center_y = x + 5, y + 5
    vertical = direction in ("U", "D")
    sign = 1 if direction in ("U", "L") else -1
    for step in range(3):
        depth = sign * (step - 1)
        if vertical:
            screen.pixel(center_x - step, center_y + depth, ink)
            screen.pixel(center_x + step, center_y + depth, ink)
        else:
            screen.pixel(center_x + depth, center_y - step, ink)
            screen.pixel(center_x + depth, center_y + step, ink)


RANK = {"U": 0, "D": 0, "L": 0, "R": 0, "+": 0,
        "Lb": 1, "Rb": 1, "A": 2, "SEL": 3, "START": 4, "B": 5}


def _hint_width(keys, action):
    width = 0
    for key in keys:
        if key in ("U", "D", "L", "R", "+"):
            width += 13
        else:
            label = {"Lb": "L", "Rb": "R"}.get(key, key)
            width += label_width(label) + 8
    width -= 2
    return width + (4 + label_width(action) if action else 0)


def footer(screen, hints):
    """Draw hints like footer() in src/ui/widgets.c; each item is (keys, action label, dimmed)."""
    hints = sorted(hints, key=lambda hint: RANK[hint[0][0]])
    total = sum(_hint_width(keys, action) for keys, action, _ in hints)
    gap = 16
    while gap > 2 and total + gap * (len(hints) - 1) > 232:
        gap -= 1
    screen.fill(0, 145, WIDTH, 15, INK)
    screen.fill(0, 145, WIDTH, 1, LINE)
    x = 4
    for index, (keys, action, dimmed) in enumerate(hints):
        width = _hint_width(keys, action)
        at = WIDTH - 4 - width if keys[0] == "B" and index == len(hints) - 1 else x
        ink = DIM if dimmed else GOLD
        key_x = at
        for key in keys:
            if key in ("U", "D", "L", "R"):
                chevron(screen, key_x, 148, key, ink)
                key_x += 13
            elif key == "+":
                screen.box(key_x, 148, 11, 11, PANEL, LINE)
                screen.fill(key_x + 5, 150, 1, 7, ink)
                screen.fill(key_x + 2, 153, 7, 1, ink)
                key_x += 13
            else:
                label = {"Lb": "L", "Rb": "R"}.get(key, key)
                screen.box(key_x, 148, label_width(label) + 6, 11, PANEL, LINE)
                screen.label(key_x + 3, 150, label, ink)
                key_x += label_width(label) + 8
        if action:
            screen.label(key_x + 2, 150, action, DIM if dimmed else PAPER)
        x += width + gap


def draw_art_placeholder(screen):
    """Use an explicitly generic art block; no repository screenshots are used."""
    screen.fill(0, 15, WIDTH, 76, BLACK)
    screen.box(57, 37, 126, 24, INK, LINE)
    screen.label(76, 46, "ART OMITTED", DIM)
    screen.fill(0, 90, WIDTH, 1, LINE)


def draw_story_unlock():
    screen = Screen()
    screen.header("Living Room", "0 / 350")
    draw_art_placeholder(screen)
    screen.box(8, 51, 224, 31, INK, GOLD)
    icon(screen, 16, 62, STAR, GOLD)
    screen.label(29, 55, "Achievement Unlocked", GOLD)
    screen.label(29, 68, "A Place for Treasure", FOCUS_TEXT)
    screen.paragraph(8, 97, 224, 3,
                     "The trophy case now holds one treasure.", PAPER)
    footer(screen, [(["U", "D", "L", "R"], "Move", False),
                    (["A"], "Act", False), (["B"], "Back", False)])
    return screen


def draw_achievement_list(chapter_name, chapter_title, unlocked_count, rows):
    screen = Screen()
    screen.header("Achievements", chapter_name)
    screen.fill(0, 15, WIDTH, 33, BLACK)
    screen.label(8, 21, chapter_title, GOLD)
    screen.label(8, 34, f"{unlocked_count} / 19 Unlocked", PAPER)
    screen.box(115, 34, 116, 8, PANEL, LINE)
    progress_width = round(112 * unlocked_count / 19)
    if progress_width:
        screen.fill(117, 36, progress_width, 4, GOLD)
    screen.fill(0, 47, WIDTH, 1, LINE)

    for index, (name, state) in enumerate(rows):
        y = 50 + index * 13
        if state == "new":
            screen.selected_row(7, y, 226, 11)
        icon_x, icon_y = 12, y + 2
        if state in ("unlocked", "new"):
            screen.box(icon_x, icon_y, 7, 7, PANEL, GOLD if state == "new" else LINE)
            if state == "new":
                icon(screen, icon_x + 1, icon_y, STAR[:5], GOLD)
            else:
                screen.pixel(icon_x + 1, icon_y + 4, GOLD)
                screen.pixel(icon_x + 2, icon_y + 5, GOLD)
                screen.pixel(icon_x + 3, icon_y + 4, GOLD)
                screen.pixel(icon_x + 4, icon_y + 3, GOLD)
                screen.pixel(icon_x + 5, icon_y + 2, GOLD)
        else:
            screen.box(icon_x, icon_y, 7, 7, PANEL, LINE)
            screen.label(icon_x + 2, icon_y, "?", DIM)
        text_color = FOCUS_TEXT if state == "new" else PAPER if state == "unlocked" else DIM
        screen.label(24, y + 2, name, text_color)
        if state == "new":
            screen.label(202, y + 2, "New", GOLD)
    footer(screen, [(["U", "D"], "Move", False),
                    (["A"], "Details", False), (["Lb", "Rb"], "Chapter", False),
                    (["B"], "Back", False)])
    return screen


def draw_clue_gated_detail():
    screen = Screen()
    screen.header("Achievement", "Zork I")
    screen.fill(0, 15, WIDTH, 130, INK)
    screen.box(8, 22, 224, 43, PANEL, GOLD)
    icon(screen, 16, 31, STAR, GOLD)
    screen.label(29, 28, "The Altar's Lesson", FOCUS_TEXT)
    screen.badge(29, 42, "Clue Found", GOLD)
    screen.fill(8, 71, 224, 1, LINE)
    screen.paragraph(12, 79, 216, 3,
                     "Read the altar clue, then use what it reveals to resolve the Cyclops encounter.",
                     PAPER)
    screen.box(8, 116, 224, 19, BLACK, LINE)
    screen.box(16, 122, 7, 7, PANEL, LINE)
    screen.label(29, 122, "Not yet earned", GOLD)
    footer(screen, [(["B"], "Back", False)])
    return screen


def draw_pause_game_tab():
    screen = Screen()
    screen.header("Paused", "West of House")
    screen.fill(0, 15, WIDTH, 63, BLACK)
    screen.box(57, 33, 126, 24, INK, LINE)
    screen.label(76, 42, "ART OMITTED", DIM)
    screen.fill(0, 78, WIDTH, 1, LINE)

    tabs = [(32, 57, "Game", True), (92, 56, "Story", False), (151, 57, "Tools", False)]
    for x, width, name, active in tabs:
        face = GOLD if active else PANEL
        screen.box(x, 83, width, 13, face, face if active else LINE)
        screen.label(x + (width - label_width(name)) // 2, 86, name,
                     INK if active else PAPER)
    screen.label(12, 86, "<", BACK)
    screen.label(222, 86, ">", BACK)

    options = [
        (9, 98, 109, "Resume", False),
        (122, 98, 109, "Save game", False),
        (9, 113, 109, "Restore saved game", False),
        (122, 113, 109, "Return to trilogy", False),
        (9, 128, 109, "Achievements", True),
    ]
    for x, y, width, text, selected in options:
        if selected:
            screen.selected_row(x, y, width, 13)
        screen.label(x + 14, y + 3, text, FOCUS_TEXT if selected else PAPER)
    footer(screen, [(["+"], "Move", False),
                    (["Lb", "Rb"], "Tabs", False),
                    (["A"], "Select", False), (["B"], "Resume", False)])
    return screen


def write_sheet(panels, path, columns=3, scale=3, title="Zork GBA UI mockups"):
    cell_width, cell_height = WIDTH * scale, HEIGHT * scale
    heading = 44 if title else 0
    rows = (len(panels) + columns - 1) // columns
    sheet_image = Image.new(
        "RGB", (columns * (cell_width + 12) + 12,
                heading + rows * (cell_height + 30) + 8), (246, 244, 238)
    )
    draw = ImageDraw.Draw(sheet_image)
    if title:
        draw.text((12, 10), title, fill=(30, 30, 30), font=ImageFont.load_default(size=24))
    caption_font = ImageFont.load_default(size=18)
    for index, (caption, screen) in enumerate(panels):
        x = 12 + (index % columns) * (cell_width + 12)
        y = heading + (index // columns) * (cell_height + 30)
        draw.text((x, y + 2), caption, fill=(40, 40, 40), font=caption_font)
        image = screen.image.resize((cell_width, cell_height), Image.Resampling.NEAREST)
        sheet_image.paste(image, (x, y + 22))
    target = Path(path)
    target.parent.mkdir(parents=True, exist_ok=True)
    sheet_image.save(target)


def achievements():
    chapter_rows = [
        ("Zork I", "The Great Underground Empire", 6, [
            ("Down the Trap Door", "unlocked"),
            ("A Note from Home", "unlocked"),
            ("Grate Expectations", "unlocked"),
            ("A Place for Treasure", "new"),
            ("Sound Investment", "unlocked"),
            ("Dam Engineer", "unlocked"),
            ("Undiscovered", "hidden"),
        ]),
        ("Zork II", "The Wizard of Frobozz", 6, [
            ("A Wizard Appears", "unlocked"),
            ("Spell Learner", "unlocked"),
            ("Spellbook in Practice", "unlocked"),
            ("Sweet Talk", "new"),
            ("Robot Wrangler", "unlocked"),
            ("A Matter of Scale", "unlocked"),
            ("Undiscovered", "hidden"),
        ]),
        ("Zork III", "The Dungeon Master", 4, [
            ("A Helping Hand", "unlocked"),
            ("Lake Diver", "unlocked"),
            ("A Can-Do Attitude", "unlocked"),
            ("Time Traveler", "new"),
            ("A Ring Through Time", "unlocked"),
            ("Museum Member", "unlocked"),
            ("Undiscovered", "hidden"),
        ]),
    ]
    return [
        ("01  Pause > Game > Achievements", draw_pause_game_tab()),
        ("02  Story unlock toast (3s)", draw_story_unlock()),
        *[(f"Achievement list · {name}",
           draw_achievement_list(name, title, unlocked, rows))
          for name, title, unlocked, rows in chapter_rows],
        ("Clue-gated detail · Zork I", draw_clue_gated_detail()),
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mock", choices=("achievements",), help="mockup set to render")
    parser.add_argument("--out", type=Path, required=True,
                        help="output directory (use a scratch path; images are not source assets)")
    parser.add_argument("--scale", type=int, default=4,
                        help="nearest-neighbor scale for individual 240x160 screens (default: 4)")
    args = parser.parse_args()
    if args.scale < 1:
        parser.error("--scale must be at least 1")
    args.out.mkdir(parents=True, exist_ok=True)
    panels = achievements()
    names = ("01-game-tab-entry.png", "02-story-unlock-toast.png",
             "03-achievements-zork-i.png", "04-achievements-zork-ii.png",
             "05-achievements-zork-iii.png", "06-clue-gated-detail.png")
    for (_, screen), name in zip(panels, names):
        screen.save(args.out / name, args.scale)
    write_sheet(panels, args.out / "overview.png", columns=3, scale=3)
    print(f"Rendered {len(panels)} mockups to {args.out}")


if __name__ == "__main__":
    main()
