#!/usr/bin/env python3
"""Build the standalone audio audition ROM from user-supplied source files."""

import argparse
import math
import os
import struct
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
OUT = ROOT / "build/audio-prototype"
RATE = 12000
GUARD_BYTES = RATE * 2


MUSIC_TARGET_DB = -22
EFFECT_TARGET_DB = -19
PEAK_LIMIT_DB = -9
ACTIVITY_THRESHOLD = 0.10  # Measure samples within 20 dB of the source peak.


def normalize(samples, target_db):
    peak = max(map(abs, samples))
    if peak == 0:
        return bytes(len(samples)), None

    active = [sample for sample in samples if abs(sample) >= peak * ACTIVITY_THRESHOLD]
    rms = math.sqrt(sum(sample * sample for sample in active) / len(active))
    target = 10 ** (target_db / 20)
    peak_limit = 10 ** (PEAK_LIMIT_DB / 20)
    gain = min(target / rms, peak_limit / peak)
    # The peak limit leaves room for both channels and bounds the quantizer.
    data = bytes(round(sample * gain * 127) & 0xFF for sample in samples)
    return data, (20 * math.log10(rms), 20 * math.log10(gain),
                  20 * math.log10(rms * gain), 20 * math.log10(peak * gain))


def render(source, limit, target_db):
    decoded = subprocess.check_output([
        "ffmpeg", "-v", "error", "-i", source, "-t", str(limit),
        "-ac", "1", "-ar", str(RATE), "-f", "f32le", "-",
    ])
    if not decoded:
        raise ValueError(f"No audio in {source}")
    samples = [sample for sample, in struct.iter_unpack("<f", decoded)]
    data, levels = normalize(samples, target_db)
    if levels is None:
        print(f"{source.name}: silent")
    else:
        before, gain, after, peak = levels
        print(f"{source.name}: active RMS {before:.1f} → {after:.1f} dBFS, "
              f"gain {gain:+.1f} dB, peak {peak:.1f} dBFS")
    return data.ljust((len(data) + 3) & ~3, b"\0")


def write_samples(music, click):
    lines = ['.section .rodata.prototype_audio,"a",%progbits']
    for name, samples in (("music", music), ("click", click)):
        path = OUT / f"{name}.pcm"
        guard = OUT / f"{name}-guard.pcm"
        path.write_bytes(samples)
        guard.write_bytes(
            (samples * ((GUARD_BYTES + len(samples) - 1) // len(samples)))[:GUARD_BYTES]
            if name == "music" else bytes(GUARD_BYTES)
        )
        symbol = f"prototype_{name}"
        lines.extend([
            ".balign 4", f".global {symbol}", f"{symbol}:", f'.incbin "{path}"',
            f".global {symbol}_end", f"{symbol}_end:", f'.incbin "{guard}"',
        ])
    assembly = OUT / "samples.S"
    assembly.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return assembly


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("music", type=Path)
    parser.add_argument("click", type=Path)
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    assembly = write_samples(render(args.music, 2, MUSIC_TARGET_DB),
                             render(args.click, 0.15, EFFECT_TARGET_DB))
    cross = os.environ.get("CROSS", "arm-none-eabi-")
    elf = OUT / "audio-prototype.elf"
    rom = OUT / "audio-prototype.gba"
    subprocess.run([
        cross + "gcc", "-mcpu=arm7tdmi", "-marm", "-O2", "-std=c11", "-Wall",
        "-Wextra", "-Werror", "-ffreestanding", "-fno-builtin", "-ffunction-sections",
        "-fdata-sections", "-nostdlib", "-Wl,--gc-sections", "-T", ROOT / "src/gba.ld",
        ROOT / "src/start.S", ROOT / "src/video.c", HERE / "demo.c", assembly, "-o", elf,
    ], check=True)
    subprocess.run([cross + "objcopy", "-O", "binary", elf, rom], check=True)
    subprocess.run(["python3", ROOT / "tools/rom.py", rom, "trilogy"], check=True)
    print(rom)


if __name__ == "__main__":
    main()
