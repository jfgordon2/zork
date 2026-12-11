#!/usr/bin/env python3
"""Generate the ROM's audio sample lists from assets/audio/manifest.tsv.

Every manifest row with a rom_order is embedded in the ROM, in that order, as
audio_<name> .. audio_<name>_end, where <name> is the file name without .pcm.
Rows with no rom_order (source layers such as dragon.pcm) are not embedded.
Keep the order stable: sound DMA can read a little past the end of a sample,
so reordering samples could change what plays at the very end of one.

Commands:

  audio_samples.py def OUTPUT.def   X-macro list read by audio_samples.S and audio.c
  audio_samples.py make OUTPUT.mk   Makefile fragment: AUDIO_PCM
"""

import csv
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "assets" / "audio" / "manifest.tsv"


class ManifestError(Exception):
    pass


def read_samples(path=MANIFEST):
    with open(path, newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle, delimiter="\t")
        if not reader.fieldnames or "asset" not in reader.fieldnames or "rom_order" not in reader.fieldnames:
            raise ManifestError(f"{path}: needs asset and rom_order columns")
        rows = list(reader)
    samples = {}
    for line, row in enumerate(rows, start=2):
        where = f"{path}:{line}"
        asset = row["asset"]
        if not asset.endswith(".pcm") or not asset[:-4].isidentifier():
            raise ManifestError(f"{where}: {asset!r} is not a .pcm file named like a C identifier")
        if not row["rom_order"]:
            continue
        if not row["rom_order"].isdigit():
            raise ManifestError(f"{where}: rom_order must be a number")
        order = int(row["rom_order"])
        if order in samples:
            raise ManifestError(f"{where}: rom_order {order} is also {samples[order]}")
        samples[order] = asset[:-4]
    if sorted(samples) != list(range(1, len(samples) + 1)):
        raise ManifestError(f"{path}: rom_order must count 1, 2, 3 ... with no gaps")
    return [samples[order] for order in sorted(samples)]


def write_def(names):
    lines = [
        "/* Generated from assets/audio/manifest.tsv by tools/audio_samples.py.",
        "   Do not edit. One AUDIO_SAMPLE(name) per embedded file, in ROM order. */",
    ]
    lines += [f"AUDIO_SAMPLE({name})" for name in names]
    lines.append("#undef AUDIO_SAMPLE")
    return lines


def write_make(names):
    lines = [
        "# Generated from assets/audio/manifest.tsv by tools/audio_samples.py. Do not edit.",
        "AUDIO_PCM = \\",
    ]
    lines += [f"    assets/audio/{name}.pcm \\" for name in names]
    lines.append("")
    return lines


WRITERS = {"def": write_def, "make": write_make}


def main(argv):
    if len(argv) != 3 or argv[1] not in WRITERS:
        raise SystemExit(f"usage: audio_samples.py {{{','.join(WRITERS)}}} OUTPUT")
    output = Path(argv[2])
    try:
        names = read_samples()
    except ManifestError as error:
        raise SystemExit(f"audio_samples.py: {error}")
    output.write_text("\n".join(WRITERS[argv[1]](names)) + "\n", encoding="utf-8")
    print(f"Wrote {argv[1]} list of {len(names)} audio samples to {output}")


if __name__ == "__main__":
    main(sys.argv)
