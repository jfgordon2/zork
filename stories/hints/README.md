# InvisiClues source data

These three JSON files are the Zork trilogy guides from the
[PRIZM HTML edition](https://github.com/dfabulich/infocom-hints-html/tree/main/scraped-json).
This material has its own copyright and is outside the trilogy source code's
MIT license.

Original material copyright 1993, 1999 Activision, Inc. PRIZM hints copyright
1999 Digby McWiggle and Steven Marsh. Graeme Cree and Paul David Doherty
supplied material, and Dan Fabulich converted PRIZM to HTML.
[Full credits](https://dfabulich.github.io/infocom-hints-html/#about-these-hints)

The build reads the checked-in files using `tools/invisiclues.py`. The
chapter menus include every public guide section, question, clue, and appendix
except the booklets' joke Sample Question, which only showed how InvisiClues
worked. The two shared About and Credits pages are documented here and online.

`context.tsv` associates selected guide questions with room IDs and, where
applicable, an object that must appear in Nearby objects. The menu displays
the shorter context label before revealing the guide's first clue.

`cartridge.json` is this project's own material, under the trilogy source
code's license, not part of the PRIZM guides. It adds a **Getting started**
section to the top of each chapter's guide, for questions the original guides
leave open or answer in terms of typed commands: where treasures go, what to do
about a dimming lamp or the thief, how to say a word with the controller, and
the difficulty options that help. Objectives and `context.tsv` link to these
questions by title, so each title must be unique within its chapter's guide.

Its `notes` add a clue right after an original clue that
assumes typed commands, a disk or paper, saying where to find the same thing in
the GBA menus. Two notes stand in for drawings the screen can't show: the Zork
II engraving and the Zork III compass rose. A few notes go ahead of a clue to
give a gentler first nudge where the original's first real clue already
narrows the search too far. A note that gives the whole answer
goes after the question's last clue, so the clues still run from vague to
specific; it replaces that clue when the two say the same thing. Each note names its question, the
clue's position, and a phrase from that clue, so the build fails if the
original guide changes under it. Notes that go after the same clue show in the reverse of
their order here. The original JSON files stay unchanged.
