#!/usr/bin/env python3
"""Report and compare the cartridge's memory budget.

`report` reads a linked ELF (build/trilogy.elf) with the cross binutils and
writes a JSON summary: section sizes, the headroom left in EWRAM and in IWRAM
above the stack reserve, and every symbol placed in the two IWRAM sections.

`compare` checks a pull request's ELF summary against its base. It fails when
a symbol that ran from IWRAM in the base still exists but has fallen back to
ROM or EWRAM: src/gba.ld picks hot code by object and function name, so moving
or renaming a function can silently slow the interpreter. It also fails when
EWRAM or IWRAM headroom drops below the given floor. Size changes are listed
for review either way.
"""

import argparse
import json
import os
import re
import subprocess
import sys

EWRAM_SIZE = 256 * 1024
# gba.ld keeps 4.5 KiB of IWRAM free below the stack top for the action-menu frame.
IWRAM_LIMIT = 0x03007F00 - 0x1200
IWRAM_SECTIONS = (".iwram_text", ".iwram")
SYMBOL = re.compile(r"^([0-9a-fA-F]+)\s.{7}\s(\S+)\s+([0-9a-fA-F]+)\s+(\S+)$")


def tool(name):
    return os.environ.get("CROSS", "arm-none-eabi-") + name


def run(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def report(elf):
    sections = {}
    for line in run(tool("size"), "-A", elf).splitlines():
        fields = line.split()
        if len(fields) == 3 and fields[0].startswith(".") and fields[1].isdigit():
            sections[fields[0]] = int(fields[1])
    symbols = {}
    iwram_end = None
    for line in run(tool("objdump"), "-t", elf).splitlines():
        match = SYMBOL.match(line.strip())
        if not match:
            continue
        address, section, size, name = match.groups()
        if name == "__iwram_end":
            iwram_end = int(address, 16)
        if section in IWRAM_SECTIONS and int(size, 16):
            symbols.setdefault(section, []).append(name)
        elif int(size, 16):
            symbols.setdefault("elsewhere", []).append(name)
    summary = {
        "sections": dict(sorted(sections.items())),
        "ewram_free": EWRAM_SIZE - sections.get(".bss", 0) - sections.get(".data", 0),
        "iwram_free": IWRAM_LIMIT - iwram_end if iwram_end is not None else None,
        "iwram_symbols": {section: sorted(set(symbols.get(section, []))) for section in IWRAM_SECTIONS},
        "other_symbols": sorted(set(symbols.get("elsewhere", []))),
    }
    return summary


def compare(base, head, min_ewram_free, min_iwram_free):
    problems = []
    lines = ["| Section | Base | Head | Change |", "| --- | ---: | ---: | ---: |"]
    for name in sorted(set(base["sections"]) | set(head["sections"])):
        before, after = base["sections"].get(name, 0), head["sections"].get(name, 0)
        if before or after:
            lines.append(f"| `{name}` | {before:,} | {after:,} | {after - before:+,} |")
    for key, label, floor in (("ewram_free", "EWRAM free", min_ewram_free),
                              ("iwram_free", "IWRAM free above the stack reserve", min_iwram_free)):
        before, after = base.get(key), head.get(key)
        if after is None:
            continue
        lines.append(f"| {label} | {before if before is None else format(before, ',')} | {after:,} | "
                     f"{'' if before is None else format(after - before, '+,')} |")
        if after < floor:
            problems.append(f"{label} is {after:,} bytes, below the {floor:,}-byte floor.")

    head_iwram = {name for names in head["iwram_symbols"].values() for name in names}
    head_other = set(head["other_symbols"])
    gone = []
    for section, names in base["iwram_symbols"].items():
        for name in names:
            if name in head_iwram:
                continue
            if name in head_other:
                problems.append(f"`{name}` ran from {section} and now runs from ROM or EWRAM.")
            else:
                gone.append(name)
    print("\n".join(lines))
    if gone:
        print("\nNo longer present (renamed, inlined, or removed; check gba.ld still names any successor):")
        for name in gone:
            print(f"- `{name}`")
    if problems:
        print("\nBudget check failed:")
        for problem in problems:
            print(f"- {problem}")
        return 1
    print("\nBudget check passed.")
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    report_parser = commands.add_parser("report", help="summarize a linked ELF as JSON")
    report_parser.add_argument("elf")
    report_parser.add_argument("output")
    compare_parser = commands.add_parser("compare", help="compare two JSON summaries")
    compare_parser.add_argument("base")
    compare_parser.add_argument("head")
    compare_parser.add_argument("--min-ewram-free", type=int, default=0)
    compare_parser.add_argument("--min-iwram-free", type=int, default=0)
    args = parser.parse_args(argv)

    if args.command == "report":
        summary = report(args.elf)
        with open(args.output, "w", encoding="utf-8") as output:
            json.dump(summary, output, indent=1)
            output.write("\n")
        print(f"EWRAM free: {summary['ewram_free']:,} bytes; IWRAM free: "
              f"{summary['iwram_free'] if summary['iwram_free'] is None else format(summary['iwram_free'], ',')} bytes; "
              f"{sum(len(v) for v in summary['iwram_symbols'].values())} symbols in IWRAM.")
        return 0
    with open(args.base, encoding="utf-8") as base, open(args.head, encoding="utf-8") as head:
        return compare(json.load(base), json.load(head), args.min_ewram_free, args.min_iwram_free)


if __name__ == "__main__":
    sys.exit(main())
