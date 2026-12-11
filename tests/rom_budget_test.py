#!/usr/bin/env python3
"""Tests for the budget comparison in tools/rom_budget.py."""

import contextlib
import io
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))

from tools.rom_budget import compare  # noqa: E402


def summary(iwram_text, other, bss=1000, iwram_free=5000):
    return {
        "sections": {".bss": bss, ".iwram_text": 4 * len(iwram_text), ".text": 100},
        "ewram_free": 262144 - bss,
        "iwram_free": iwram_free,
        "iwram_symbols": {".iwram_text": sorted(iwram_text), ".iwram": ["vm"]},
        "other_symbols": sorted(other),
    }


def run(base, head, **floors):
    with contextlib.redirect_stdout(io.StringIO()) as output:
        status = compare(base, head, floors.get("ewram", 0), floors.get("iwram", 0))
    return status, output.getvalue()


def test_unchanged_passes():
    base = summary(["opcode_add", "doBranch"], ["main"])
    assert run(base, base)[0] == 0


def test_function_falling_back_to_rom_fails():
    base = summary(["opcode_add", "difficulty_death_call"], ["main"])
    head = summary(["opcode_add"], ["main", "difficulty_death_call"])
    status, output = run(base, head)
    assert status == 1 and "difficulty_death_call" in output, output


def test_removed_function_is_listed_but_passes():
    base = summary(["opcode_add", "old_name"], ["main"])
    head = summary(["opcode_add"], ["main"])
    status, output = run(base, head)
    assert status == 0 and "old_name" in output, output


def test_headroom_floor():
    base = summary(["opcode_add"], ["main"], bss=1000)
    head = summary(["opcode_add"], ["main"], bss=261000)
    assert run(base, head, ewram=2048)[0] == 1
    assert run(base, head, ewram=1024)[0] == 0
    assert run(base, summary(["opcode_add"], ["main"], iwram_free=100), iwram=512)[0] == 1


if __name__ == "__main__":
    test_unchanged_passes()
    test_function_falling_back_to_rom_fails()
    test_removed_function_is_listed_but_passes()
    test_headroom_floor()
    print("ROM budget comparison tests passed.")
