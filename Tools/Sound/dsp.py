"""Small mono synthesis and mixing tools for DoubleTake. No samples or plug-ins."""
from __future__ import annotations

import numpy as np

SR = 32000
TAU = 2 * np.pi


def time(seconds):
    return np.arange(max(1, round(seconds * SR)), dtype=np.float64) / SR


def zeros(seconds):
    return np.zeros(max(1, round(seconds * SR)), dtype=np.float64)


def rms(x):
    return np.sqrt(np.mean(x * x) + 1e-20)


def scale(x):
    return x / rms(x)


def gate(t, up=0.002, down=0.018):
    """Half-cosine at either edge, with a sustain between."""
    left = np.minimum(t / up, 1)
    right = np.minimum((t[-1] - t) / down, 1)
    return np.sin(0.5 * np.pi * left) ** 2 * np.sin(0.5 * np.pi * right) ** 2


def phase(f0):
    return (TAU / SR) * np.cumsum(f0)


def pitch(note):
    return 440 * 2 ** ((note - 69) / 12)


def put(mix, seconds, sound, gain=1.0, wrap=False):
    """Start an event in seconds. Wrapped sends preserve tails over the loop boundary."""
    n = len(mix)
    at = round(SR * seconds)
    if wrap:
        at %= n
        if len(sound) > n:
            raise ValueError("A loop event exceeds its parent loop.")
        first = min(n - at, len(sound))
        mix[at:at + first] += gain * sound[:first]
        if first < len(sound):
            mix[:len(sound) - first] += gain * sound[first:]
    else:
        src = max(-at, 0)
        dest = max(at, 0)
        count = min(n - dest, len(sound) - src)
        if count > 0:
            mix[dest:dest + count] += gain * sound[src:src + count]
    return mix


def band(x, low=0, high=14500, shape=2.0, loop=False):
    """Smooth zero-phase high/low shelves for noise excitation and resonators."""
    n = len(x) if loop else (1 << (len(x) - 1).bit_length())
    hz = np.fft.rfftfreq(n, 1 / SR)
    weight = 1.0 / np.sqrt(1 + np.power(hz / high, shape * 2))
    if low:
        weight *= 1 / np.sqrt(1 + np.power(low / np.maximum(1., hz), shape * 2))
    return np.fft.irfft(np.fft.rfft(x, n) * weight, n)[:len(x)]


def grain(rng, t, low, high, shape=2.0, loop=False):
    """Unit RMS, independently seeded, spectrally shaped noise."""
    return scale(band(rng.standard_normal(len(t)), low, high, shape, loop))


def gesture(rng, t, freq, amount=1):
    steps = max(2, int(freq * t[-1] + 1))
    return np.interp(t, np.linspace(0., t[-1], steps), rng.uniform(-amount, amount, steps))


def swell(rng, t, period_min, period_max, partials=6):
    """Periodic slow modulation with integer cycles in the parent buffer."""
    length = len(t) / SR
    lo = max(1, round(length / period_max))
    hi = max(lo + 1, round(length / period_min))
    y = np.zeros_like(t)
    for _ in range(partials):
        y += np.sin(TAU * rng.integers(lo, hi + 1) * t / length + rng.uniform(0, TAU))
    return y / max(np.max(np.abs(y)), 1e-8)


def modes(t, frequencies, amplitudes, decays, phase0=0.):
    x = np.zeros_like(t)
    for f, a, d in zip(frequencies, amplitudes, decays):
        x += a * np.sin(TAU * f * t + phase0) * np.exp(-t / d)
    return x


def noise_hit(rng, length, decay, low, high, up=.0008, modulation=0):
    t = time(length)
    envelope = np.exp(-t / decay) * gate(t, up, min(.025, length * .15))
    if modulation:
        envelope *= 1.0 + gesture(rng, t, 82., modulation)
    return envelope * grain(rng, t, low, high)


def room(rng, dry, tail=.32, amount=.22, loop=False, color=4700):
    """Early reflections followed by a damped synthetic diffuse return."""
    t = time(tail)
    echo = grain(rng, t, 120, color)
    ir = echo * gate(t, .024, .08) * np.exp(-t * 6.2 / tail)
    ir *= .8 / max(np.sqrt(np.sum(ir * ir)), 1e-9)
    for wall_time, amplitude in [(.012, .31), (.0237, -.28), (.032, .21), (.0554, .13)]:
        ir[round(wall_time * SR)] += amplitude
    n = len(dry) if loop else 1 << (len(dry) + len(ir) - 1).bit_length()
    wet = np.fft.irfft(np.fft.rfft(dry, n) * np.fft.rfft(ir, n), n)[:len(dry)]
    return dry + wet * amount


def master(x, peak=-4., drive=.22, loop=False, hp=27):
    """Gentle tape compression, rumble removal and conservative peak normalization."""
    y = band(x, hp, 13600, 3, loop)
    amplitude = max(rms(y), 1e-7)
    y = np.tanh(y * drive / amplitude)
    y -= np.mean(y)
    if loop:
        # Retain exact tempo and duration. Choose a quiet low-slope sample
        # within 2 ms of the downbeat to ease codec resets at the seam.
        window = np.arange(-64, 64)
        cost = np.abs(y[window]) + np.abs(y[window] - y[window - 1]) * 2
        y = np.roll(y, -int(window[np.argmin(cost)]))
        # Ease the tiny residual offset around the chosen crossing. Adjacent
        # samples at the join now agree exactly, even if playback starts cold.
        bias = (y[-1] + y[0]) * .5
        taper = .5 + .5 * np.cos(np.linspace(0., np.pi, 96))
        y[:96] -= bias * taper
        y[-96:] -= bias * taper[::-1]
        y[0] = y[-1] = 0.
    else:
        y *= gate(time(len(x) / SR), .0006, min(.04, len(y) / SR * .16))
    return y * (10 ** (peak / 20) / max(np.max(np.abs(y)), 1e-8))
