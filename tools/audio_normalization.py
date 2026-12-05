"""Fixed-gain normalization and signed 8-bit PCM quantization."""

import math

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
