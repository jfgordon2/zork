"""Build the review page from the host renderer's focus export."""

import csv
import html
import json
from pathlib import Path
import sys

from PIL import Image


def main():
    history = Path(__file__).resolve().parent
    frames = Path(sys.argv[1])
    output = history / "review"
    output.mkdir(exist_ok=True)
    rooms = {entry["room"]: entry["asset"] for entry in json.loads((history / "manifest.json").read_text())}
    rooms.update({73: "cliff_base", 109: "cliff_top", 218: "cliff_ledge_upper_shelf"})
    with (frames / "frames.tsv").open() as stream:
        records = list(csv.DictReader(stream, delimiter="\t"))
    sections = []
    for room, asset in sorted(rooms.items()):
        matches = [r for r in records if r["chapter"] == "3" and int(r["room"]) == room]
        name = matches[0]["room_name"] if matches else asset.replace("z3_", "").replace("_", " ").title()
        figures = [
            f'<figure><img src="../../../../assets/{asset}.png"><figcaption>Background</figcaption></figure>'
        ]
        for index, record in enumerate(matches):
            filename = f"{room}-{index + 1}.png"
            with Image.open(frames / record["file"]) as image:
                image.convert("RGB").save(output / filename)
            label = html.escape(record["target_name"])
            figures.append(f'<figure><img src="{filename}"><figcaption>{label} · view {index + 1}</figcaption></figure>')
        sections.append(f'<section><h2>{room} · {html.escape(name)}</h2>{"".join(figures)}</section>')
    page = """<!doctype html><html lang="en"><meta charset="utf-8">
<title>Connected passage review</title><style>
body{background:#17191c;color:#eee;font:16px system-ui;max-width:1100px;margin:auto;padding:20px}
section{border-top:1px solid #555;padding:12px 0}figure{display:inline-block;margin:6px;vertical-align:top}
img{width:360px;max-width:100%;image-rendering:pixelated}figcaption{color:#bbb}
</style><h1>Connected passage review</h1>
<p>Backgrounds and available host-rendered focus views at game resolution. Focus views
show the states reached by the route replay. They do not cover every possible story state.</p>"""
    (output / "index.html").write_text(page + "".join(sections) + "</html>\n")


if __name__ == "__main__":
    main()
