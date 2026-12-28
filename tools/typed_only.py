#!/usr/bin/env python3
"""Compare what typing can get from the stories with what the buttons can.

Builds nearly every sentence form each story's parser accepts, has
build/typed-only-sweep try them in every state it can reach, and keeps the
answers no menu, order or spoken line also gets. tests/golden/typed-only.tsv
lists the ones reviewed and left to Enter command: jokes, stock refusals, and
other words for something a menu already does. A new answer fails the check,
so a clue cannot be left to typing unnoticed.

    typed_only.py SWEEP REVIEWED OUTPUT_DIR [--update]
"""

import collections
import pathlib
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor

ROOT = pathlib.Path(__file__).resolve().parent.parent
SAVES = ROOT / "qa" / "mgba-room-gallery"
ALPHABETS = ("abcdefghijklmnopqrstuvwxyz", "ABCDEFGHIJKLMNOPQRSTUVWXYZ", " \n0123456789.,!?_#'\"/\\-:()")
# Dictionary words keep six letters, and the grammar lists a preposition's
# synonyms in no useful order.
PREPOSITIONS = {"throug": "with", "below": "under", "beneat": "under", "u": "up", "d": "down"}
# Actions 0 to 17 talk to the program (save, score, script) and not the story;
# 30 and 143 are its bug report and debugging win.
PROGRAM_ACTIONS = {*range(18), 30, 143}
SMALL_WORDS = {"with", "through", "from", "off", "out", "over", "under", "behind", "about", "for", "around",
               "across", "down", "and", "the"}
ECHO = re.compile(r"^(\S+) \1 \.\.\.$")  # The Loud Room repeats the last word.
HEADER = ["# Answers only Enter command gets, reviewed: jokes, stock refusals, and other words",
          "# for what a menu does. Compared by `make test-typed-only`; `make typed-only-update`",
          "# rewrites it. # stands for a thing's name. Columns: story, answer, a command that gets it."]


class Story:
    def __init__(self, path):
        self.data = path.read_bytes()

    def word(self, address):
        return self.data[address] << 8 | self.data[address + 1]

    def dictionary_text(self, address):
        text, alphabet = "", 0
        for at in (address, address + 2):
            for shift in (10, 5, 0):
                code = self.word(at) >> shift & 31
                if code in (4, 5):
                    alphabet = code - 3
                    continue
                if code > 5:
                    text += ALPHABETS[alphabet][code - 6]
                alphabet = 0
        return text

    def forms(self):
        """(objects, verb, preposition) for one wording of each sentence the grammar takes."""
        table = self.word(8)
        table += 1 + self.data[table]
        size, count = self.data[table], self.word(table + 1)
        verbs, prepositions = collections.defaultdict(list), collections.defaultdict(list)
        for entry in range(table + 3, table + 3 + size * count, size):
            text = self.dictionary_text(entry)
            flags, first, second = self.data[entry + 4:entry + 7]
            if flags & 0x40:
                verbs[first if flags & 3 == 1 else second].append(text)
            if flags & 0x08:
                prepositions[first if flags & 3 == 0 else second].append(text)

        def preposition(number):
            text = prepositions[number][0]
            return PREPOSITIONS.get(text, text)

        found, seen = [], set()
        for verb in sorted(verbs, reverse=True):
            at = self.word(self.word(14) + 2 * (255 - verb))
            for line in range(self.data[at]):
                objects, first, second, *_, action = self.data[at + 1 + 8 * line:at + 9 + 8 * line]
                if action in PROGRAM_ACTIONS or (action, objects, first, second) in seen:
                    continue
                seen.add((action, objects, first, second))
                words = verbs[verb][0] + (" " + preposition(first) if first else "")
                found.append((objects, words, preposition(second) if objects == 2 and second else ""))
        return found


def sentences(reply):
    return [part.strip() for part in re.split(r'(?<=[.!?"])(?<! [A-Z]\.)\s+', reply) if part.strip()]


def sweep(job):
    """Run one story's sweep and return its message and its typed-only answers."""
    program, game, directory = job
    forms = Story(ROOT / "stories" / f"zork{game + 1}.z3").forms()
    form_path, save_path = directory / f"typed-only-forms-{game + 1}.tsv", directory / f"typed-only-saves-{game + 1}.txt"
    result_path = directory / f"typed-only-results-{game + 1}.tsv"
    form_path.write_text("".join("%d\t%s\t%s\n" % form for form in forms), encoding="utf-8")
    saves = sorted(SAVES.rglob("*.sav"))
    save_path.write_text("".join(f"{save.relative_to(ROOT)}\n" for save in saves), encoding="utf-8")
    message = subprocess.run([program, str(game), form_path, save_path, result_path], cwd=ROOT, check=True,
                             capture_output=True, text=True).stdout.strip()

    names, typed, reached = set(), [], set()
    with open(result_path, encoding="utf-8", errors="replace") as stream:
        for line in stream:
            kind, command, reply = line.rstrip("\n").split("\t", 2)
            if kind == "N":
                names.add(command.lower())
            elif kind == "B":
                reached.update((command, part) for part in sentences(reply))
            else:
                typed.append((command, reply))
    names = sorted((name for name in names if len(name) > 2 and name not in ("you", "way")), key=len, reverse=True)
    named = re.compile(r"\b(?:%s)\b" % "|".join(map(re.escape, names)))

    def masked(command, sentence, known={}):
        text = known.get(sentence)
        if text is None:
            text = known[sentence] = named.sub("#", re.sub(r"\([^)]*\)", "", sentence.lower()))
        for word in set(re.findall(r"[a-z']{3,}", command.lower())[1:]) - SMALL_WORDS:
            if word in text:
                text = re.sub(r"\b%s\w*" % re.escape(word), "#", text)
        text = re.sub(r"\d+", "N", text)
        text = re.sub(r"\b(?:an?|the|some) #", "#", re.sub(r"#(?: #)+", "#", text))
        return re.sub(r"#(?: #)+", "#", text).strip()

    by_button = {part.lower() for _, part in reached}
    masked_buttons = {masked(command, part) for command, part in reached}
    answers = {}
    for command, reply in typed:
        for part in sentences(reply):
            if part.lower() in by_button or ECHO.match(part):
                continue
            text = masked(command, part)
            if len(text) > 3 and text not in masked_buttons:
                # The shortest command, so the list does not depend on the order tried.
                if text not in answers or (len(command), command) < (len(answers[text]), answers[text]):
                    answers[text] = command
    return message, answers


def main(arguments):
    update = "--update" in arguments
    program, reviewed_path, directory = [pathlib.Path(a).resolve() for a in arguments if a != "--update"]
    with ProcessPoolExecutor(3) as pool:
        results = list(pool.map(sweep, [(program, game, directory) for game in range(3)]))
    rows = {}
    for game, (message, answers) in enumerate(results):
        print(message)
        rows.update({(str(game + 1), text): command for text, command in answers.items()})
    if update:
        lines = ["\t".join((*key, rows[key])) for key in sorted(rows)]
        reviewed_path.write_text("\n".join(HEADER + lines) + "\n", encoding="utf-8")
        print(f"Wrote {len(lines)} typed-only answers to {reviewed_path}. Review the diff.")
        return 0
    reviewed = set()
    for line in reviewed_path.read_text(encoding="utf-8").splitlines():
        if not line.startswith("#"):
            reviewed.add(tuple(line.split("\t")[:2]))
    added, gone = sorted(rows.keys() - reviewed), sorted(reviewed - rows.keys())
    for game, text in added:
        print(f"Only typing gets this in Zork {game}: {text}\n    > {rows[game, text]}")
    for game, text in gone:
        print(f"No longer only typed in Zork {game}: {text}")
    if added or gone:
        print("Give a new answer a menu action, or accept the list with `make typed-only-update`.")
        return 1
    print(f"Every other answer has a button; {len(rows)} reviewed ones are left to Enter command.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
