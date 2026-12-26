"""Modeled water, yacht interior, wordless human texture and champagne fizz."""
from __future__ import annotations

import numpy as np

from dsp import SR, TAU, band, gate, gesture, grain, modes, noise_hit, phase, put, room, scale, swell, time, zeros


def droplet(rng, center=1160.):
    t = time(rng.uniform(.028, .082))
    x = phase(center * (.86 + .34 * (1 - np.exp(-85 * t))))
    ring = np.sin(x) + .18 * np.sin(1.96 * x)
    return ring * np.exp(-rng.uniform(82., 168.) * t) * gate(t, .0013, .009)


def glass(rng, pitch=1.):
    t = time(.97)
    knock = .52 * grain(rng, t, 1650, 10400) * np.exp(-222 * t)
    knock += .4 * np.sin(TAU * t * 937) * np.exp(-77 * t)
    resonance = modes(t, pitch * np.array([1460, 1466, 2601, 3324, 4094, 5620, 8620]),
                      [.59, .24, .31, .38, .35, .14, .087], [.28, .23, .14, .156, .101, .086, .085])
    return (knock + resonance) * gate(t, .0005, .126)


def sea(rng):
    # Soft engine harmonic under broad water wash. All long modulators close
    # on an integer number of cycles; individual wave tails wrap separately.
    t = time(25.)
    water = grain(rng, t, 53, 311, 2, True) * (.27 + .13 * swell(rng, t, 4., 13.))
    water += grain(rng, t, 340, 1400, 2, True) * (.106 + .061 * swell(rng, t, 2., 12.))
    water += grain(rng, t, 1200, 4800, 2, True) * (.035 + .019 * swell(rng, t, .8, 6.))
    water += (.052 * np.sin(TAU * t * 61.12) + .022 * np.sin(TAU * t * 122.24)) * (1 + .32 * swell(rng, t, .5, 4.1))
    for wave in [0., 1.6, 4.8, 7.4, 8.9, 12.2, 15.4, 17.4, 20.9, 22.3]:
        length = rng.uniform(1.6, 3.75)
        wt = time(length)
        rise = rng.uniform(.25, .61)
        pulse = gate(wt, rise, length - rise) * (1 + gesture(rng, wt, 9, .24))
        swash = .61 * grain(rng, wt, 118, 440) + .27 * grain(rng, wt, 530, 1280)
        swash += .15 * grain(rng, wt, 1260, 4800) * (1 + gesture(rng, wt, 39, .5))
        level = rng.uniform(.5, 1.)
        put(water, wave, swash * pulse, level, True)
        for _ in range(12):
            at = wave + rise + rng.uniform(-.3, .91)
            put(water, at, noise_hit(rng, .36, .085, 168, 612, .015, .64), level * rng.uniform(.15, .56), True)
            put(water, at + .02, noise_hit(rng, .33, .071, 1000, 6300, .015, .4), level * rng.uniform(.036, .126), True)
        for _ in range(78):
            at = wave + rise + rng.uniform(0., 1.61)
            put(water, at, droplet(rng, rng.uniform(295, 2170)), level * rng.uniform(.04, .146), True)
    return water


def vowel(rng, seconds, fundamental, base, air=False):
    """Pulse excitation, three gliding formants and turbulent breath. No words."""
    t = time(seconds)
    rise = rng.uniform(-2.6, 2.1)
    end = rng.uniform(-2.6, 1.8)
    drift = np.interp(t / seconds, [0., .29, .68, 1.], [rise, .2, -.3, end])
    f0 = fundamental * np.exp2((drift + gesture(rng, t, 22., .18)) / 12.)
    phase0 = np.cumsum(f0 * (1 + gesture(rng, t, 312., .023))) / SR
    p = np.mod(phase0, 1.)
    # A short closure excites all formants up through the soft-palate range.
    pulse = np.exp(-.5 * ((p - .48) / (.000069 * fundamental)) ** 2)
    n = 1 << (len(t) - 1).bit_length()
    hz = np.fft.rfftfreq(n, 1 / SR)
    vocal = np.fft.rfft(pulse - pulse.mean(), n)
    def tract(peaks):
        response = .031 * np.exp(-hz / 1670)
        for center, width, gain in zip(peaks, [58, 86, 154], [1., .72, .58]):
            response += gain / (1 + np.square((hz - center * base) / width))
        return scale(np.fft.irfft(vocal * response, n)[:len(t)])
    vowels = [(670, 1100, 2440), (282, 2140, 2720), (461, 906, 2590),
              (562, 1710, 2390), (327, 1460, 2500), (833, 1360, 2410), (490, 1910, 2660)]
    a = tract(vowels[rng.integers(len(vowels))])
    b = tract(vowels[rng.integers(len(vowels))])
    curve = np.interp(t / seconds, [0., .2, .57, 1.], [.16, .0, .68, 1.])
    tone = a * (1 - curve) + b * curve
    aspirate = grain(rng, t, 810, 4380, 2)
    tone += (.31 if air else .112) * aspirate
    tone *= 1 + gesture(rng, t, 52., .19)
    return tone * gate(t, min(.025, seconds * .25), min(.059, seconds * .47))


def phrase(rng, length, f0, laughing=False):
    mix = zeros(length)
    point = rng.uniform(.0, .06)
    base = rng.uniform(.87, 1.04) if f0 < 152 else rng.uniform(1.04, 1.18)
    drift = rng.uniform(-.096, .075)
    while point + .071 < length:
        duration = min(length - point, rng.uniform(.102, .17) if laughing else rng.uniform(.104, .263))
        span = point / length
        note = f0 * (1.03 + drift * span + rng.uniform(-.143, .158))
        if laughing:
            note *= 1.18 - .24 * span
        vel = rng.uniform(.42, 1.25) * (1 - .48 * span)
        put(mix, point, vowel(rng, duration, note, base, laughing), vel)
        if laughing or rng.random() < .68:
            put(mix, point - .036, noise_hit(rng, .12, .065, rng.uniform(620,2300), 6500, .016), vel * rng.uniform(.1,.43))
        point += duration + (rng.uniform(.012, .041) if laughing else rng.uniform(-.071, .048))
    return mix


def crowd(rng, close=False):
    length = .923 if close else 24.
    t = time(length)
    voices = zeros(length)
    strands = 9 if close else 30
    for performer in range(strands):
        f0 = rng.uniform(108., 156.) if performer % 2 == 0 else rng.uniform(176., 235.)
        at = rng.uniform(-.16, .173) if close else rng.uniform(-1.4, 1.55)
        position_gain = rng.uniform(.58, .93)
        while at < length:
            duration = rng.uniform(.48, .85) if close else rng.uniform(.62, 2.57)
            laugh = rng.random() < .125
            utterance = phrase(rng, duration, f0 * rng.uniform(.88, 1.09), laugh)
            put(voices, at, utterance, position_gain * rng.uniform(.67, 1.25), not close)
            at += duration + rng.uniform(.46, 2.12)
    # Blend distant talkers and room tone around the near voices.
    voices = band(voices, 149, 2320 if close else 2210, 2., not close)
    voices += .64 * grain(rng, t, 186, 963, 3., not close)
    voices += .23 * grain(rng, t, 1320, 4470, 2., not close)
    if close:
        return room(rng, voices * gate(t, .117, .371), .31, .376)
    voices *= 1 + .32 * swell(rng, t, 2., 11.)
    voices = room(rng, voices, .78, .72, True, 2130)
    for _ in range(15):
        at = rng.uniform(0., length)
        volume = rng.uniform(.316, 1.17)
        put(voices, at, glass(rng, rng.uniform(.74, 1.48)), volume, True)
        if rng.random() < .4:
            put(voices, at + .108, glass(rng, rng.uniform(.78, 1.16)), volume * .72, True)
    for _ in range(39):
        put(voices, rng.uniform(0, length), noise_hit(rng, .27, .066, 96, 620, .009), rng.uniform(.29, .83), True)
    return voices
