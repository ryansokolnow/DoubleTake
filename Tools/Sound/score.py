"""Two original instrumental cues for the upper-deck DJ, written for mono playback."""
from __future__ import annotations

import numpy as np

from dsp import SR, TAU, band, gate, gesture, grain, noise_hit, phase, pitch, put, room, time, zeros


def bass(note, duration, soft=False):
    t = time(duration + .11)
    f = pitch(note)
    x = phase(f * (1 + .031 * np.exp(-63 * t) - .003 * np.exp(-10 * t)))
    body = np.sin(x) + .47 * np.sin(2 * x) * np.exp(-2.7 * t)
    body += .19 * np.sin(3 * x) * np.exp(-6 * t) + .09 * np.sin(4 * x) * np.exp(-10 * t)
    attack = .13 * np.sin(6 * x + 1.8 * np.sin(x)) * np.exp(-64 * t)
    return (body + attack) * np.exp(-1.6 * t) * gate(t, .021 if soft else .007, .11)


def keys(note, duration, soft=False):
    # Bell-like electric piano. Slowly detuned tine and darker pickup sound.
    t = time(duration + .36)
    x = TAU * pitch(note) * t
    index = (.43 if soft else .93) * np.exp(-9.2 * t) + .12
    phase_mod = index * np.sin(2.006 * x) + .12 * np.exp(-18 * t) * np.sin(5.1 * x)
    y = np.sin(x + phase_mod) + .46 * np.sin(.9972 * x + .5 * phase_mod)
    y += .13 * np.sin(2 * x) * np.exp(-3.3 * t)
    return y * (.74 + .26 * np.exp(-5 * t)) * np.exp(-1.36 * t) * gate(t, .009, .36)


def nylon(rng, note, duration):
    # A plucked string with a moving comb of partials, independent decay
    # constants and a short fingernail transient at the plectrum.
    t = time(duration + .19)
    f = pitch(note)
    x = phase(f * (1 + .0038 * np.exp(-48 * t) + .0018 * np.sin(TAU * t * 4.9)))
    y = np.zeros_like(t)
    point = rng.uniform(.14, .24)
    for h in range(1, min(15, int(12600 / f))):
        pluck = np.sin(h * np.pi * point) / (h ** 1.23)
        body = .8 + .32 * np.exp(-((h * f - 450) / 240) ** 2)
        y += pluck * body * np.sin(h * x * (1 + h * h * .000014)) * np.exp(-(1.9 + .66 * h) * t)
    y += .092 * grain(rng, t, 1150, 6500) * np.exp(-170 * t)
    return y * gate(t, .0022, .19)


def horn(rng, note, duration, breath=1.):
    # Muted, breathy lead with a slight upward scoop and late player vibrato.
    t = time(duration + .12)
    f = pitch(note)
    vib = .008 * np.sin(TAU * t * 5.25) * np.clip((t - .13) * 6, 0., 1.)
    x = phase(f * (1 - .055 * np.exp(-64 * t) + vib + gesture(rng, t, 22, .001)))
    y = .86 * np.sin(x) + .43 * np.sin(2 * x + .35) + .165 * np.sin(3 * x + .67)
    y += (.14 * np.sin(x * 4) + .082 * np.sin(x * 5)) * np.exp(-6 * t)
    y += .024 * breath * grain(rng, t, 690, 3000) * (1 + 5 * np.exp(-55 * t))
    return y * gate(t, .039, .145) * (1 - .29 * t / t[-1])


def flute(rng, note, duration):
    t = time(duration + .18)
    f = pitch(note)
    vib = .0045 * np.sin(TAU * t * 5.3) * np.minimum(t * 8, 1.)
    x = phase(f * (1 - .026 * np.exp(-50 * t) + vib + gesture(rng, t, 35, .001)))
    y = .78 * np.sin(x) + .14 * np.sin(2 * x) + .05 * np.sin(3 * x)
    air = grain(rng, t, 1250, 3800) * (.025 + .17 * np.exp(-36 * t))
    return (y + air) * gate(t, .028, .17) * np.exp(-1.2 * t)


def kick(rng, soft):
    t = time(.42)
    x = phase((57 if soft else 52) + 87 * np.exp(-43 * t) + 219 * np.exp(-215 * t))
    y = np.sin(x) * np.exp(-(12 if soft else 10.2) * t)
    y += .22 * np.sin(2 * x) * np.exp(-25 * t)
    y += (.14 if soft else .23) * grain(rng, t, 950, 3900) * np.exp(-265 * t)
    return np.tanh(1.4 * y) * gate(t, .0008, .043)


def snare(rng, soft):
    t = time(.31)
    body = (.61 * np.sin(TAU * t * 191) + .22 * np.sin(TAU * t * 343)) * np.exp(-34 * t)
    crack = grain(rng, t, 1050, 7200) * np.exp(-24 * t)
    if soft:
        body += .48 * np.sin(TAU * t * 726) * np.exp(-61 * t)
        crack *= .43
    else:
        for offset in [0., .009, .015, .027]:
            put(crack, offset, noise_hit(rng, .11, .013, 940, 2500), .55)
    return (body + crack) * gate(t, .0008, .028)


def hat(rng, sustain, brush=False):
    t = time(.03 + 5 * sustain)
    hiss = grain(rng, t, 4400 if brush else 6150, 12300, 4)
    metallic = np.sin(TAU * t * 5202) * np.sin(TAU * t * 1944)
    if not brush:
        hiss += .35 * metallic
    return hiss * gate(t, .009 if brush else .0008, .02) * np.exp(-t / sustain)


def conga(rng, top):
    t = time(.28)
    x = phase((257. if top else 179.) * (1 + .17 * np.exp(-50 * t)))
    membrane = (.84 * np.sin(x) + .29 * np.sin(1.57 * x) + .12 * np.sin(2.24 * x)) * np.exp(-17 * t)
    slap = .32 * grain(rng, t, 1450, 7200) * np.exp(-98 * t)
    return (membrane + slap) * gate(t, .0013, .031)


# Chords use fretted/tine voicings above a separate bass part. Each pair in
# the score is a MIDI root and an ordered four- or five-note voicing.
HOUSE = [
    (31, [58, 62, 65, 69]), (36, [58, 62, 64, 69]), (29, [57, 60, 64, 67]), (38, [54, 60, 63, 69]),
    (31, [53, 58, 62, 69]), (36, [52, 58, 62, 69]), (33, [55, 60, 64, 71]), (38, [54, 60, 64, 69]),
    (34, [53, 57, 60, 62]), (33, [55, 60, 62, 64]), (31, [53, 58, 62, 69]), (36, [52, 58, 62, 69]),
    (29, [53, 57, 64, 67]), (34, [53, 57, 60, 65]), (33, [55, 60, 63, 67]), (38, [54, 60, 63, 69]),
]
TERRACE = [
    (33, [55, 59, 60, 64]), (38, [54, 60, 64, 71]), (31, [54, 57, 59, 62]), (36, [52, 59, 62, 67]),
    (30, [52, 57, 60, 64]), (35, [51, 57, 60, 66]), (28, [55, 59, 62, 66]), (40, [56, 62, 65, 71]),
    (33, [55, 59, 60, 64]), (38, [54, 60, 64, 69]), (31, [55, 59, 62, 66]), (40, [56, 62, 65, 71]),
]
# Beat, pitch and duration. Short phrases leave space for nearby voices.
SUNSET_CALL = [
    (1.50, 74, .4), (2.0, 77, .6), (2.75, 76, .22), (3.00, 74, .35),
    (3.75, 70, .43), (4.5, 69, .71), (5.50, 67, .39), (6.0, 64, 1.14),
    (8.75, 65, .45), (9.50, 69, .40), (10., 72, .44), (10.75, 76, .60),
    (12.5, 75, .4), (13., 72, .4), (13.75, 69, .8), (15.5, 66, .4),
    (17.50, 67, .34), (18., 70, .64), (18.75, 69, .20), (19., 67, .38),
    (19.75, 74, .52), (20.50, 76, .71), (21.50, 79, 1.21), (23.25, 76, .48),
    (24.5, 72, .68), (25.50, 71, .34), (26., 69, .51), (27., 67, .46),
    (28.75, 69, .52), (29.5, 66, .45), (30., 62, .94),
]
SUNSET_ANSWER = [
    (33.75, 72, .53), (34.5, 74, .66), (35.25, 77, .38), (35.75, 76, .69),
    (36.75, 72, .63), (37.5, 69, .81), (39., 67, .21), (39.5, 64, .35),
    (41., 65, .54), (41.75, 70, .6), (42.5, 69, .63), (43.5, 67, .31),
    (44.25, 64, .51), (45., 62, 1.17),
    (49.5, 69, .42), (50., 72, .48), (50.75, 76, .48), (51.5, 79, .48),
    (52.5, 77, .76), (53.5, 74, .62), (54.25, 72, .86),
    (56.5, 75, .30), (57., 72, .65), (58., 67, .42), (58.75, 69, .42),
    (60., 66, .75), (61.5, 69, .29), (62., 72, .62), (63.25, 69, .53),
]
TERRACE_GUITAR = [
    (.5, 64, .76), (1.5, 67, .47), (2.25, 71, .48), (3., 72, .72),
    (4.25, 71, .50), (5., 69, .86), (6.5, 66, .51), (7.5, 62, .39),
    (8., 59, .83), (9.25, 62, .67), (10.25, 66, .75), (11., 67, .46),
    (12., 71, .55), (13.5, 67, .24), (14., 64, 1.18),
    (17., 69, .65), (17.75, 72, .63), (18.5, 76, .71), (19.75, 72, .31),
    (20.5, 71, .53), (21.25, 69, .65), (22., 66, .53), (23., 63, .53),
    (24., 64, .75), (25.75, 71, .43), (26.5, 74, .65), (27.5, 71, .54),
    (28.5, 68, .67), (29.5, 65, .67), (30.5, 62, .5), (31.5, 59, .45),
]
TERRACE_REPRISE = [
    (32.75, 76, .66), (33.50, 79, 1.0), (35., 76, .5),
    (36.5, 74, .81), (37.5, 72, .6), (38.5, 69, .64), (39.25, 66, .6),
    (40.5, 67, .6), (41.5, 71, .85), (42.5, 74, 1.15),
    (44.25, 77, .52), (45., 76, .75), (46.5, 71, .61),
]


def lounge(rng, second=False):
    chords = TERRACE if second else HOUSE
    beat = .6 if second else .5
    length = len(chords) * 4 * beat
    drums, bottom, comp, melody = (zeros(length) for _ in range(4))

    def add(stem, when, event, velocity, human=.004):
        swing = (.019 if second else .011) if round(when * 4) % 2 else 0
        offset = when * beat + rng.uniform(-human, human) + swing
        put(stem, offset, event, velocity * rng.uniform(.94, 1.06), wrap=True)

    for bar_index, (root, notes) in enumerate(chords):
        bar = 4 * bar_index
        fill = bar_index % 4 == 3
        if second:
            kicks = [0, 1.75, 2.5] if bar_index % 2 == 0 else [0, 1.5, 2.75]
        else:
            kicks = [0, 1, 2, 3] if bar_index != 15 else [0, 1, 2]
        for hit in kicks:
            add(drums, bar + hit, kick(rng, second), .67 if hit == 0 else .56, .001)
        for hit in [1, 3]:
            add(drums, bar + hit + .018, snare(rng, second), .36 if second else .255)
        if fill:
            add(drums, bar + 3.53, snare(rng, second), .109)
            add(drums, bar + 3.75, snare(rng, second), .153)
        for tick in range(16):
            if tick % 2 == 1 and rng.random() > (.42 if second else .62):
                continue
            off = tick % 4 == 2
            tail = .058 if off and not second else rng.uniform(.011, .024)
            add(drums, bar + tick / 4, hat(rng, tail, second or tick % 2),
                (.066 if off else .026) * rng.uniform(.82, 1.15))
        for when, high in ([(.75, 1), (2.25, 0), (3.5, 1)] if second else [(1.75, 1), (2.75, 0), (3.5, 1)]):
            if rng.random() < .75:
                add(drums, bar + when, conga(rng, high), rng.uniform(.117, .18))
        if bar_index % 4 == 0:
            add(drums, bar, hat(rng, .23, True), .081)

        following = chords[(bar_index + 1) % len(chords)][0]
        if second:
            line = [(0, root, 1.02), (1.5, root + 7, .36), (2., root + 12, .62), (3.25, root + 7, .45)]
            if bar_index % 2:
                line = [(0, root, .62), (1.25, root + 7, .41), (2.5, root + 12, .44), (3.5, following - 1, .37)]
        else:
            line = [(0, root, .4), (.75, root + 12, .27), (1.5, root + 7, .36),
                    (2.25, root, .42), (3.0, root + 12, .29), (3.5, following - 1, .38)]
            if bar_index % 2:
                line = [(0, root, .55), (1., root + 7, .29), (1.75, root + 12, .38),
                        (2.5, root + 7, .51), (3.5, following + 1, .26)]
        for when, note, duration in line:
            add(bottom, bar + when, bass(note, duration * beat, second), .40 if when == 0 else .325)

        accents = [(0, 1.37), (1.75, .57), (3., .91)] if second else [(.5, .59), (1.75, .42), (2.5, .99)]
        if bar_index % 2:
            accents = [(0, 1.84), (2.5, .91)] if second else [(.5, 1.10), (2., .42), (3.25, .52)]
        if fill:
            accents = [(0, 1.8), (2.5, .67)]
        for when, sustain in accents:
            for j, tone in enumerate(notes):
                add(comp, bar + when + j * .009, keys(tone, sustain * beat, second), .068 + j * .008, .003)
        for when in ([.75, 2.75] if second else [1.25, 3.5]):
            if bar_index % 4 != 3:
                for j, tone in enumerate(reversed(notes[1:])):
                    add(comp, bar + when + .018 * j, nylon(rng, tone + (0 if second else 12), .06), .087, .002)

    if second:
        for when, note, duration in TERRACE_GUITAR:
            add(melody, when, nylon(rng, note, duration * beat), .403, .013)
            if duration >= .65:
                add(melody, when + .022, nylon(rng, note + 12, duration * beat), .091, .011)
        for when, note, duration in TERRACE_REPRISE:
            add(melody, when, flute(rng, note, duration * beat), .207, .011)
    else:
        for when, note, duration in SUNSET_CALL:
            add(melody, when, horn(rng, note, duration * beat), .183, .009)
        for when, note, duration in SUNSET_ANSWER:
            add(melody, when, nylon(rng, note, duration * beat), .42, .010)

    # The return is circular so the room carries the final note into bar one.
    delay = band(melody, 330, 3900, 2, True)
    melody += .19 * np.roll(delay, round(beat * .75 * SR))
    melody += .092 * np.roll(delay, round(beat * 1.5 * SR))
    drums = room(rng, drums, .31, .105, True)
    comp = room(rng, comp, .82, .238, True)
    melody = room(rng, melody, .89, .31, True)
    t = time(length)
    duck = 1 - (.065 if second else .18) * np.exp(-20 * np.mod(t, beat))
    return drums + bottom * .91 + (comp + melody) * duck
