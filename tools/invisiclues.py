#!/usr/bin/env python3
"""Compile the authorized PRIZM hint guides into the cartridge's topic tree.

Each guide opens with this cartridge's own Getting started section, read from
stories/hints/cartridge.json, ahead of the original sections. The originals are
compiled word for word, except that the same file can add an "On this cartridge"
note after a clue written for typed commands or disks, or stand in for a drawing
the GBA screen can't show. A note marked "before" goes ahead of its clue, for a
question whose first original clue already gives the whole answer, or to give a
gentler nudge ahead of a clue that narrows the search too far.
"""

import json
import pathlib
import re
import sys
from html.parser import HTMLParser


class HintText(HTMLParser):
    """Convert PRIZM's HTML fragments to lines the GBA font can display."""

    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.parts = []

    def handle_starttag(self, tag, attrs):
        if tag in ("p", "div", "pre", "br", "li"):
            self.parts.append("\n")
        if tag == "li":
            self.parts.append("- ")

    def handle_endtag(self, tag):
        if tag in ("p", "div", "pre", "li"):
            self.parts.append("\n")

    def handle_data(self, data):
        self.parts.append(data)


def plain_text(value):
    parser = HintText()
    parser.feed(value.replace("\r\n", "\n").replace("\r", "\n"))
    parser.close()
    lines = (re.sub(r"[ \t]+", " ", line).strip() for line in "".join(parser.parts).split("\n"))
    return "\n".join(line for line in lines if line)


FONT = pathlib.Path(__file__).resolve().parent.parent / "src" / "font.c"


def drawable_characters():
    """Characters the cartridge font has a glyph for; any other draws as a question mark."""
    keys = re.findall(r"\['(\\.|[^'\\])'\]\s*=", FONT.read_text(encoding="utf-8"))
    return {key[-1] for key in keys} | {"\n"}


DRAWABLE = drawable_characters()


def c_string(value):
    missing = sorted(set(value) - DRAWABLE)
    if missing:
        raise ValueError(f"src/font.c has no glyph for {''.join(missing)!r} in: {value[:80]}")
    return json.dumps(value.replace("\r\n", "\n").replace("\r", "\n"), ensure_ascii=True).replace("?", "\\?")


def cartridge_section(title, questions, path):
    """A guide menu holding this cartridge's own questions, each with its clues."""
    if not title or not questions:
        raise ValueError(f"Invalid cartridge hint section in {path}")
    children = []
    for question in questions:
        clues = question.get("clues")
        if not question.get("title") or not clues or not all(isinstance(clue, str) and clue.strip() for clue in clues):
            raise ValueError(f"Invalid cartridge hint question in {path}: {question.get('title')}")
        children.append({"title": question["title"], "child": {"type": "hints", "hints": clues}})
    return {"title": title, "child": {"type": "menu", "children": children}}


def apply_notes(root, notes, path):
    """Add each cartridge note after its original clue, before it, or in place of it."""
    questions = {}

    def collect(node):
        for child in node.get("children", []):
            if child["child"]["type"] == "hints":
                questions.setdefault(child["title"], []).append(child["child"]["hints"])
            elif child["child"]["type"] == "menu":
                collect(child["child"])

    collect(root)
    # Later clues first, so each note's index still points at the original clue.
    for note in sorted(notes, key=lambda note: note.get("clue", -1), reverse=True):
        matches = questions.get(note.get("question"), [])
        if len(matches) != 1:
            raise ValueError(f"Cartridge note must identify one question in {path}: {note.get('question')}")
        clues, index, text = matches[0], note.get("clue"), note.get("text")
        if not isinstance(index, int) or not 0 <= index < len(clues) or note.get("shows", "") not in clues[index]:
            raise ValueError(f"Cartridge note no longer matches its clue in {path}: {note.get('question')}")
        if not isinstance(text, str) or not text.strip():
            raise ValueError(f"Invalid cartridge note in {path}: {note.get('question')}")
        if note.get("replaces"):
            clues[index] = text
        elif note.get("before"):
            clues.insert(index, text)
        else:
            clues.insert(index + 1, text)


def emit_guide(path, prefix, output, extra=None, notes=()):
    root = json.loads(path.read_text(encoding="utf-8"))
    # The website presents the two shared About and Credits pages separately.
    root["children"] = root["children"][2:]
    # The booklets' joke Sample Question only showed how InvisiClues worked.
    root["children"] = [child for child in root["children"] if child["title"].strip() != "Sample Question"]
    apply_notes(root, notes, path)
    if extra:
        root["children"].insert(0, extra)
    nodes = [None]

    def add(node, index, title, parent):
        kind = node["type"]
        if kind == "menu":
            children = node["children"]
            first = len(nodes)
            nodes.extend([None] * len(children))
            for offset, child in enumerate(children):
                add(child["child"], first + offset, child["title"], index)
            nodes[index] = (title, parent, first, len(children), "NULL")
        elif kind in ("hints", "items", "page"):
            clues = node["hints"] if kind == "hints" else [node["content"]]
            if not clues or not all(isinstance(clue, str) and clue.strip() for clue in clues):
                raise ValueError(f"Invalid hint content in {path}: {title}")
            name = f"{prefix}_clues_{index}"
            output.append(f"static const char *const {name}[] = {{")
            output.extend(f"    {c_string(plain_text(clue))}," for clue in clues)
            output.append("};")
            nodes[index] = (title, parent, 0, len(clues), name)
        else:
            raise ValueError(f"Unknown hint node type in {path}: {kind}")

    add(root, 0, "InvisiClues", 0)
    # Next steps and context.tsv find questions by title, so a cartridge
    # question must not share its title with any other question in the guide.
    questions = [title for title, _, _, _, clues in nodes if clues != "NULL"]
    for child in extra["child"]["children"] if extra else []:
        if questions.count(child["title"]) != 1:
            raise ValueError(f"Cartridge hint repeats a question title in {path}: {child['title']}")
    output.append(f"static const HintEntry {prefix}[] = {{")
    for title, parent, first, count, clues in nodes:
        output.append(f"    {{{c_string(title)}, {clues}, {parent}, {first}, {count}}},")
    output.append("};")
    return [(index, title) for index, (title, _, _, _, clues) in enumerate(nodes) if clues != "NULL"]


def emit_context(path, guides, output):
    output.append("static const ContextHint contextual_hints[] = {")
    seen = set()
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        chapter, rooms, target, label, question = line.split("\t")
        chapter, target = int(chapter) - 1, int(target)
        if not 0 <= chapter < len(guides) or not 0 <= target <= 0xFFFF or not label:
            raise ValueError(f"Invalid context mapping: {line}")
        matches = [index for index, title in guides[chapter] if title == question]
        if len(matches) != 1:
            raise ValueError(f"Context must identify one guide entry: {question}")
        for room in map(int, rooms.split(",")):
            key = chapter, room, matches[0]
            if not 1 <= room <= 255 or key in seen:
                raise ValueError(f"Invalid or repeated context: {line}")
            seen.add(key)
            output.append(f"    {{{chapter}, {room}, {target}, {matches[0]}, {c_string(label)}}},")
    output.append("};")


def main():
    destination, context, cartridge, *inputs = map(pathlib.Path, sys.argv[1:])
    if len(inputs) != 3:
        raise SystemExit("Usage: invisiclues.py OUTPUT CONTEXT_TSV CARTRIDGE_JSON ZORK1_JSON ZORK2_JSON ZORK3_JSON")
    extra = json.loads(cartridge.read_text(encoding="utf-8"))
    if len(extra.get("guides", [])) != len(inputs):
        raise ValueError(f"{cartridge} must list questions for each of the three guides")
    notes = extra.get("notes", [[] for _ in inputs])
    if len(notes) != len(inputs):
        raise ValueError(f"{cartridge} must list notes for each of the three guides")
    sections = [cartridge_section(extra.get("section"), questions, cartridge) for questions in extra["guides"]]
    output = ["/* Generated by tools/invisiclues.py from stories/hints. */"]
    guides = [emit_guide(path, f"invisiclues_{chapter}", output, section, chapter_notes)
              for chapter, (path, section, chapter_notes) in enumerate(zip(inputs, sections, notes), 1)]
    output.append("static const HintEntry *const invisiclues[] = {invisiclues_1, invisiclues_2, invisiclues_3};")
    emit_context(context, guides, output)
    destination.write_text("\n".join(output) + "\n", encoding="ascii")


if __name__ == "__main__":
    main()
