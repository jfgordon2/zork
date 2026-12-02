#!/usr/bin/env python3
"""Render the trilogy's synthesized and layered sound assets."""

import argparse
from array import array
import math
from pathlib import Path
import random
import runpy

ROOT = Path(__file__).resolve().parents[1]
RATE = 12000
normalize = runpy.run_path(str(ROOT / "qa/audio-prototype/build.py"))["normalize"]


def peak_pcm(samples, peak):
    max_amplitude = max(map(abs, samples))
    return bytes(round(peak * sample / max_amplitude) & 255 for sample in samples)


def roar():
    rng = random.Random(205)
    rumble = texture = 0.0
    samples = []
    for i in range(4 * RATE + 1200):
        noise = rng.uniform(-1, 1)
        rumble += 0.049 * (noise - rumble)
        texture += 0.27 * (noise - texture)
        ripple = 1.0 + 0.12 * math.sin(math.tau * 1.25 * i / RATE)
        samples.append((rumble * 0.7 + texture * 0.3) * ripple)
    for i in range(1200):
        weight = i / 1200
        samples[i] = samples[-1200 + i] * (1 - weight) + samples[i] * weight
    return peak_pcm(samples[:-1200], 25)


def echo():
    samples = [0.0] * (RATE * 3 // 4)
    for delay, gain in ((0, 1.0), (0.11, 0.50), (0.24, 0.27), (0.39, 0.14), (0.56, 0.06)):
        offset = round(delay * RATE)
        for i in range(RATE // 9):
            t = i / RATE
            envelope = min(1.0, t / 0.003) * math.exp(-46 * t) * (1 - 9 * t)
            tone = math.sin(math.tau * 417 * t) + 0.37 * math.sin(math.tau * 649 * t)
            samples[offset + i] += envelope * tone * gain
    return peak_pcm(samples, 42)


def stinger(notes):
    samples = []
    for pitch in notes:
        for i in range(2160):
            t = i / RATE
            envelope = min(t / 0.009, 1) * (1 - t / 0.18) ** 2
            samples.append(envelope * (math.sin(math.tau * pitch * t) + 0.2 * math.sin(math.tau * pitch * 2 * t)))
    return normalize(samples, -19)[0]


def blast():
    rng = random.Random(182)
    rumble = 0
    samples = []
    for i in range(6000):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        rumble += 0.13 * (noise - rumble)
        samples.append(min(t / 0.002, 1) * (1 - t / 0.5) ** 2 *
                       (0.6 * noise * math.exp(-32 * t) + 1.4 * rumble))
    return normalize(samples, -19)[0]


def fusion():
    samples = []
    for i in range(9600):
        t = i / RATE
        envelope = min(t / 0.24, 1) * (1 - t / 0.8) ** 1.5
        phase = math.tau * (260 * t + 410 * t * t)
        samples.append(envelope * (math.sin(phase) + 0.4 * math.sin(phase * 1.5) + 0.23 * math.sin(phase * 2.02)))
    return normalize(samples, -19)[0]


def hood_reveal():
    samples = []
    for i in range(9600):
        t = i / RATE
        envelope = min(t / 0.13, 1) * (1 - t / 0.8) ** 2
        phase = math.tau * (392 * t - 86 * t * t)
        samples.append(envelope * (math.sin(phase) + 0.42 * math.sin(phase * 1.5)))
    return normalize(samples, -23)[0]


def time_travel():
    samples = []
    for i in range(RATE):
        t = i / RATE
        envelope = math.sin(math.pi * t) ** 1.5
        phase = math.tau * (175 * t + 490 * t * t)
        samples.append(envelope * (math.sin(phase) + 0.30 * math.sin(phase * 1.46 + 4 * math.sin(math.tau * 3 * t))))
    return normalize(samples, -21)[0]


def drink():
    rng = random.Random(22)
    samples = []
    for i in range(3840):
        t = i / RATE
        envelope = math.sin(math.pi * t / 0.32) ** 3
        bubble = math.sin(math.tau * (185 * t + 140 * t * t) + 1.9 * math.sin(math.tau * 13 * t))
        samples.append(envelope * (bubble + 0.27 * rng.uniform(-1, 1)))
    return normalize(samples, -25)[0]


def rope():
    rng = random.Random(11)
    low = 0.0
    samples = []
    for i in range(6000):
        t = i / RATE
        raw = rng.uniform(-1, 1)
        low += 0.19 * (raw - low)
        scrape = math.sin(math.pi * min(t / 0.44, 1)) ** 2
        knot = math.exp(-((t - 0.37) / 0.014) ** 2)
        samples.append((low + 0.1 * (raw - low)) * (0.45 * scrape + knot))
    return normalize(samples, -23)[0]


def secret():
    samples = []
    for i in range(5760):
        t = i / RATE
        sample = 0
        for delay, pitch in ((0, 440), (0.10, 659)):
            age = t - delay
            if age >= 0:
                sample += min(age / 0.025, 1) * math.exp(-11 * age) * (1 - t / 0.48) * math.sin(math.tau * pitch * age)
        samples.append(sample)
    return normalize(samples, -26)[0]


def wreck():
    rng = random.Random(169)
    rumble = 0
    samples = []
    for i in range(RATE):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        rumble += 0.12 * (noise - rumble)
        impact = sum(gain * math.exp(-18 * (t - delay))
                     for delay, gain in ((0, 1), (0.14, 0.55), (0.28, 0.28)) if t >= delay)
        samples.append(min(t / 0.002, 1) * (1 - t) ** 2 * impact * (0.5 * noise + rumble))
    return normalize(samples, -20)[0]


def balloon_motion(landing):
    rng = random.Random(1691 if landing else 1690)
    low = wood = 0.0
    samples = []
    for i in range(7200):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        low += 0.09 * (noise - low)
        wood += 0.29 * (noise - wood)
        if landing:
            impact = min(t / 0.004, 1) * math.exp(-23 * t)
            creak = max(0.0, t - 0.055)
        else:
            impact = 0
            creak = t
        envelope = min(creak / 0.06, 1) * (1 - t / 0.6) ** 2
        pitch = 145 * t + (-32 if landing else 83) * t * t
        samples.append(impact * (0.9 * low + 0.44 * math.sin(math.tau * 112 * t)) +
                       envelope * (0.58 * (wood - low) +
                                   0.21 * math.sin(math.tau * pitch + 2 * low)))
    return normalize(samples, -22)[0]


def carousel():
    rng = random.Random(144)
    samples = []
    gear = 0.0
    for i in range(9600):
        t = i / RATE
        gear += 0.24 * (rng.uniform(-1, 1) - gear)
        rotation = math.tau * (7 * t + 3 * t * t)
        pulse = 0.38 + 0.62 * max(0, math.cos(rotation)) ** 4
        envelope = min(t / 0.09, 1) * (1 - t / 0.8) ** 1.5
        hum = math.sin(math.tau * (127 * t + 21 * t * t))
        samples.append(envelope * (0.24 * hum + pulse * gear))
    return normalize(samples, -23)[0]


def cell_door():
    rng = random.Random(183)
    samples = []
    grit = 0.0
    for i in range(9000):
        t = i / RATE
        grit += 0.34 * (rng.uniform(-1, 1) - grit)
        scrape = max(0.0, math.sin(math.pi * t / 0.34)) ** 2 if t < 0.34 else 0
        age = t - 0.34
        ring = 0.0
        if age >= 0:
            ring = min(age / 0.003, 1) * math.exp(-15 * age) * (
                0.30 * math.sin(math.tau * 171 * age) + 0.34 * math.sin(math.tau * 512 * age)
                + 0.20 * math.sin(math.tau * 739 * age) + 0.45 * grit)
        samples.append(0.55 * scrape * grit + ring)
    return normalize(samples, -20)[0]


def thief_defeat():
    rng = random.Random(164)
    samples = []
    low = cloth = 0.0
    for i in range(7920):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        low += 0.085 * (noise - low)
        cloth += 0.36 * (noise - cloth)
        stumble = math.sin(math.pi * t / 0.27) ** 2 if t < 0.27 else 0.0
        age = t - 0.24
        fall = 0.0
        if age >= 0:
            fall = min(age / 0.006, 1) * math.exp(-19 * age) * (
                0.72 * low + 0.36 * math.sin(math.tau * (102 * age - 20 * age * age)))
        samples.append(0.7 * stumble * (cloth - low) + fall)
    return normalize(samples, -20)[0]


def quake(rocks):
    rng = random.Random(136)
    rumble = 0
    samples = []
    for i in range(14400):
        t = i / RATE
        rumble += 0.051 * (rng.uniform(-1, 1) - rumble)
        envelope = math.sin(math.pi * t / 1.2) ** 1.5
        debris = rocks[i - 1200] / 127 if 1200 <= i < 1200 + len(rocks) else 0
        samples.append(envelope * (rumble + debris * 0.75))
    return normalize(samples, -19)[0]


def riddle(rocks, thunder):
    offset = 4200
    samples = [((thunder[i] if i < len(thunder) else 0) +
                (0.37 * rocks[i - offset] if i >= offset else 0)) / 127
               for i in range(offset + len(rocks))]
    return normalize(samples, -21)[0]


def water():
    rng = random.Random(37)
    overlap = RATE // 2
    samples = []
    low = current = ripple = 0.0
    for i in range(12 * RATE + overlap):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        low += 0.008 * (noise - low)
        current += 0.14 * (noise - current)
        ripple += 0.55 * (noise - ripple)
        swell = 0.85 + 0.12 * math.sin(math.tau * 0.33 * t) + 0.10 * math.sin(math.tau * 0.57 * t)
        samples.append(swell * (0.8 * current + 0.14 * (ripple - current)) + 1.7 * low)
    for i in range(overlap):
        weight = i / overlap
        samples[i] = samples[-overlap + i] * (1 - weight) + samples[i] * weight
    return normalize(samples[:-overlap], -24)[0]


def terrain_bed(name, seconds):
    rng = random.Random(419 if name == "volcano" else 731)
    overlap = RATE
    samples = []
    low = mid = high = 0.0
    for i in range(seconds * RATE + overlap):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        low += 0.028 * (noise - low)
        mid += 0.13 * (noise - mid)
        high += 0.44 * (noise - high)
        if name == "volcano":
            swell = 0.66 + 0.14 * math.sin(math.tau * t / 11) + 0.08 * math.sin(math.tau * t / 6.7)
            samples.append(swell * (2.1 * low + 0.30 * mid + 0.10 * (high - mid)))
        else:
            swell = 0.62 + 0.16 * math.sin(math.tau * t / 3.9 + 0.8 * math.sin(t / 4.5))
            lap = max(0, math.sin(math.tau * t / 2.6 + 0.5 * math.sin(t / 3.1))) ** 5
            samples.append(swell * (0.33 * mid + 0.52 * low) + lap * 0.36 * (high - mid))
    for i in range(overlap):
        weight = i / overlap
        samples[i] = samples[-overlap + i] * (1 - weight) + samples[i] * weight
    return samples[:-overlap]


def pool_hiss():
    rng = random.Random(82)
    low = steam = 0.0
    samples = []
    for i in range(12000):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        low += 0.04 * (noise - low)
        steam += 0.23 * (noise - steam)
        attack = min(t / 0.018, 1)
        envelope = attack * (1 - t) ** 1.7
        samples.append(envelope * (0.66 * (steam - low) + 0.19 * (noise - steam)))
    return normalize(samples, -22)[0]


def dragon_finale():
    samples = [0.0] * 24000
    for name, offset, length, gain, attack, release in (
        ("dragon", 0, 7680, 0.9, 48, 480),
        ("pool_hiss", 4300, 12000, 0.77, 600, 1200),
        ("aragain_falls", 7900, 16100, 1.25, 1800, 5400),
    ):
        layer = array("b", (ROOT / f"assets/audio/{name}.pcm").read_bytes()[:length])
        for i, sample in enumerate(layer):
            envelope = min(i / attack, (len(layer) - 1 - i) / release, 1.0)
            samples[offset + i] += gain * envelope * sample / 127
    return normalize(samples, -20)[0]


def hades_bell():
    rng = random.Random(168)
    samples = []
    for i in range(12000):
        t = i / RATE
        ring = sum(gain * math.exp(-decay * t) * math.sin(math.tau * pitch * t)
                   for pitch, gain, decay in ((440, 0.65, 4), (703, 0.30, 7), (1131, 0.18, 10)))
        age = t - 0.31
        clunk = 0
        if age >= 0:
            clunk = min(age / 0.004, 1) * math.exp(-35 * age) * (
                0.22 * rng.uniform(-1, 1) + 0.39 * math.sin(math.tau * 175 * age))
        samples.append((min(t / 0.002, 1) * ring + clunk) * min((1 - t) / 0.05, 1))
    return normalize(samples, -21)[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    rocks = array("b", (ROOT / "assets/audio/mirror_rotate.pcm").read_bytes())
    explosion = blast()
    clips = {
        "roar": roar(), "echo": echo(), "blast": explosion,
        "death": stinger((330, 247, 147)), "revival": stinger((262, 330, 392)),
        "fusion": fusion(), "hood_reveal": hood_reveal(), "time_travel": time_travel(),
        "drink": drink(), "rope": rope(), "secret": secret(), "wreck": wreck(),
        "balloon_lift": balloon_motion(False), "balloon_land": balloon_motion(True),
        "carousel": carousel(), "cell_door": cell_door(), "thief_defeat": thief_defeat(),
        "quake": quake(rocks), "riddle": riddle(rocks, array("b", explosion)),
        "water": water(), "pool_hiss": pool_hiss(),
        "dragon_finale": dragon_finale(),
        "hades_bell": hades_bell(),
        "volcano": normalize(terrain_bed("volcano", 28), -24)[0],
        "still_water": normalize(terrain_bed("still_water", 26), -24)[0],
    }
    for name, pcm in clips.items():
        (args.output / (name + ".pcm")).write_bytes(pcm)


if __name__ == "__main__":
    main()
