#!/usr/bin/env python3
"""Validate the GBA headers of the two built ROMs."""

import hashlib
import pathlib
import sys

GBA_LOGO_SHA256 = "08a0153cfd6b0ea54b938f7d209933fa849da0d56f5a34c481060c9ff2fad818"


def check(path, title, game_code):
    rom = pathlib.Path(path).read_bytes()
    assert len(rom) >= 0xC0, f"{path}: too short"
    assert rom[3] == 0xEA, f"{path}: missing ARM entry branch"
    assert hashlib.sha256(rom[4:0xA0]).hexdigest() == GBA_LOGO_SHA256, f"{path}: boot logo mismatch"
    assert rom[0xA0:0xA0 + len(title)] == title, f"{path}: title mismatch"
    assert rom[0xAC:0xB0] == game_code, f"{path}: game code mismatch"
    assert rom[0xB2] == 0x96, f"{path}: fixed byte mismatch"
    checksum = (-sum(rom[0xA0:0xBD]) - 0x19) & 0xFF
    assert rom[0xBD] == checksum, f"{path}: header checksum mismatch"


if __name__ == "__main__":
    assert len(sys.argv) == 3, "usage: rom_header_test.py TRILOGY.gba DEMO.gba"
    check(sys.argv[1], b"ZORK TRILOGY", b"ZKTE")
    check(sys.argv[2], b"ZORK I DEMO\0", b"ZK1E")
    print("ROM headers passed.")
