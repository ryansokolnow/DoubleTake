"""Close foley, radio and musical stings. All exciters and resonances are synthesized."""
from __future__ import annotations

import numpy as np

from ambience import crowd, droplet, glass
from dsp import TAU, gate, gesture, grain, modes, noise_hit, phase, pitch, put, room, time, zeros
from score import bass, keys, nylon


def wood(rng, scale=1., hollow=1.):
    t = time(.34)
    body = modes(t, np.array([149., 208., 322., 572., 893., 1250.]) * scale,
                 [.61, .71, .43, .39, .24, .21], np.array([.056, .066, .041, .021, .015, .013]) * hollow)
    body += .28 * grain(rng, t, 720 * scale, 4350) * np.exp(-110 * t)
    body += .21 * grain(rng, t, 163, 672) * np.exp(-40 * t)
    return body * gate(t, .0014, .028)


def metal(rng, ratio=1.):
    """Short high-Q contacts sit under the broader noise of a spring or catch."""
    t = time(.139)
    y = modes(t, np.array([721, 1413, 2032, 3498, 4791]) * ratio,
              [.14, .21, .16, .09, .106], [.009, .012, .014, .011, .007])
    y += .74 * grain(rng, t, 1130 * ratio, 8310) * np.exp(-147 * t)
    y += .32 * grain(rng, t, 448 * ratio, 1404) * np.exp(-109 * t)
    return gate(t, .00052, .019) * y


def tap(rng, base=153., decay=.046, up=.001):
    t = time(max(decay * 6, .1))
    click = grain(rng, t, .49 * base, 1.84 * base, 3) * np.exp(-t / decay)
    click += .36 * grain(rng, t, 2.37 * base, 4.65 * base) * np.exp(-2.2 * t / decay)
    click += .58 * np.sin(TAU * t * base) * np.exp(-t / decay)
    return click * gate(t, up, .022)


def fabric(rng, length, tone=1., paper=False):
    t = time(length)
    rasp = (1 + gesture(rng, t, 135, .56)) * (1 + gesture(rng, t, 34., .55))
    y = grain(rng, t, 640 * tone, 2410 * tone, 3) * rasp
    y += grain(rng, t, 228 * tone, 780 * tone) * .73
    y += grain(rng, t, 3020 * tone, min(13400, 5300 * tone)) * (.52 if paper else .24)
    if paper:
        # Irregular small brittle impacts as printed stock bends.
        for _ in range(25):
            put(y, rng.uniform(0., length), noise_hit(rng, .022, .0043, 730, 11000, .0003), rng.uniform(.2, 1.6))
    return y * gate(t, .31 * length, .64 * length)


def tone(note, seconds, metallic=.14):
    t = time(seconds)
    x = pitch(note) * TAU * t
    body = np.sin(x) + metallic * np.sin(2.013 * x) + .12 * np.sin(3.936 * x)
    return body * np.exp(-4 * t / seconds) * gate(t, .008, .08)


def poured(rng):
    y = zeros(1.48)
    t = time(.98)
    x = grain(rng, t, 460, 2300) + .4 * grain(rng, t, 2550, 6800)
    x *= gate(t, .145, .251) * (1. + gesture(rng, t, 43, .39))
    put(y, .04, x, .18)
    put(y, .02, glass(rng, .782), .21)
    for when, strength in [(0., .98), (.188, .74), (.382, .49), (.536, .67), (.709, .44)]:
        # Bottle air pockets alternate with brighter impacts in the flute.
        put(y, when, noise_hit(rng, .195, .049, 125, 610, .019, .35), .26 * strength)
        put(y, when + .021, droplet(rng, rng.uniform(282, 476)), 1.53 * strength)
    for _ in range(242):
        at = rng.uniform(.041, .983)
        put(y, at, droplet(rng, (652 + 901 * at) * rng.uniform(.69, 1.85)), rng.uniform(.08, .38))
    put(y, .328, noise_hit(rng, 1.078, .51, 3000, 11000, .23, .32), .176)
    for at in [1.047, 1.186]:
        put(y, at, droplet(rng, rng.uniform(1460, 2330)), .26)
    return y


def shutter(rng):
    y = zeros(.76)
    for when, value, strength in [(0., 1.35, .61), (.026, .67, .78), (.064, 1.012, 1.), (.112, 1.39, .5)]:
        put(y, when, metal(rng, value), strength)
        put(y, when + .0017, tap(rng, rng.uniform(445, 700), .012), .64 * strength)
    t = time(.34)
    rpm = np.interp(t, [0., .048, .202, .29, .34], [260, 720, 644, 683, 301])
    x = phase(rpm * (1. + gesture(rng, t, 49, .013)))
    gear = .64 * np.sin(x) + .32 * np.sin(2 * x) + .26 * np.sin(3 * x)
    gear *= .91 + .3 * np.sin(.146 * x)
    gear += 1.02 * grain(rng, t, 670, 3000)
    put(y, .157, gear * gate(t, .037, .062), .084)
    put(y, .486, metal(rng, .736), .367)
    return y


def vessel(rng):
    t = time(2.22)
    body = zeros(2.22)
    detune = gesture(rng, t, 21, .0017)
    for f, gain, delay in [(116.5, 1., .0), (174.8, .44, .047), (233.6, .2, .082)]:
        x = phase(f * (1 + detune - .037 * np.exp(-19.1 * t) - .051 * np.clip((t - 1.02) / .31, 0., 1.)))
        horn = .6 * np.sin(x) + .71 * np.sin(2 * x) + .54 * np.sin(3 * x + .3)
        horn += .32 * np.sin(4 * x) + .15 * np.sin(5 * x + .8) + .09 * np.sin(7 * x)
        horn += .06 * grain(rng, t, 90, 740)
        horn *= gate(t, .137, .721) * (1 - np.clip((t - 1.07) / .25, 0., 1.))
        put(body, delay, np.tanh(horn), gain)
    put(body, .032, noise_hit(rng, .82, .219, 400, 1800, .064, .25), .084)
    put(body, 1.07, noise_hit(rng, .67, .18, 108, 902, .055, .28), .095)
    return room(rng, body, 1.36, .43, color=1360)


def sting(rng, win):
    y = zeros(2.34 if win else 1.91)
    roots = [36, 41] if win else [38, 33]
    chords = [[52, 58, 62, 69], [53, 57, 64, 67, 72]] if win else [[54, 60, 63, 69], [52, 55, 60, 64]]
    motif = [(0., 67), (.131, 70), (.252, 74), (.491, 76), (.751, 77), (1.10, 81)] if win else [
        (.012, 69), (.175, 66), (.346, 63), (.687, 60)]
    for i, chord in enumerate(chords):
        at = .0 if i == 0 else (.742 if win else .642)
        put(y, at, bass(roots[i], .52 + i * .43, True), .62)
        for k, n in enumerate(chord):
            put(y, at + k * .007, keys(n, .41 if i == 0 else 1., True), .22)
    for at, note in motif:
        put(y, at, nylon(rng, note, .47), .72)
        put(y, at + .012, tone(note, .72), .207)
    put(y, .0, noise_hit(rng, .52, .1, 2500, 6900, .024), .12)
    return room(rng, y, .87, .35)


def foley(rng, name):
    if name == 'Tick':
        y = zeros(.087)
        put(y, .0, tap(rng, 998, .0053), .82)
        put(y, .002, metal(rng, 1.14), .19)
    elif name == 'Select':
        y = zeros(.297)
        put(y, .0, tap(rng, 570, .011), .68)
        put(y, .037, metal(rng, 1.23), .49)
        put(y, .051, tone(79, .229), .31)
    elif name == 'Step':
        y = zeros(.418)
        put(y, .0, tap(rng, 117, .043, .0068), .73)
        put(y, .004, wood(rng, .913, .62), .29)
        put(y, .002, noise_hit(rng, .098, .019, 480, 2150, .0022), .187)
        put(y, .038, fabric(rng, .126, .615), .045)
        put(y, .074, tap(rng, 144, .031, .01), .31)
        put(y, .085, noise_hit(rng, .123, .042, 325, 1470, .009, .3), .099)
        put(y, .117, noise_hit(rng, .116, .027, 1200, 4600, .016, .61), .021)
    elif name == 'Door':
        y = zeros(.757)
        put(y, .0, metal(rng, .61), .732)
        put(y, .021, tap(rng, 165, .041), .41)
        t = time(.389)
        rail = .147 * grain(rng, t, 81, 277) + .029 * grain(rng, t, 530, 2390)
        rail *= gate(t, .06, .106) * (1. + .43 * np.sin(phase(43. + gesture(rng, t, 9, 18.))))
        put(y, .017, rail)
        put(y, .041, fabric(rng, .336, .42), .044)
        put(y, .381, tap(rng, 119, .067), .677)
        put(y, .386, wood(rng, .91, .56), .296)
        put(y, .411, metal(rng, .56), .48)
        put(y, .438, metal(rng, 1.14), .23)
    elif name == 'Knock':
        y = zeros(.821)
        for at, strength in [(.0, 1.), (.169, .88), (.417, .813)]:
            put(y, at, wood(rng, rng.uniform(.887, .91), 1.22), strength * .77)
            put(y, at, tap(rng, rng.uniform(180., 246.), .041), .43 * strength)
            put(y, at + .002, noise_hit(rng, .09, .011, 735, 3020), .26 * strength)
    elif name == 'Latch':
        y = zeros(.318)
        put(y, .0, metal(rng, 1.19), .61)
        put(y, .032, metal(rng, .576), .76)
        put(y, .067, noise_hit(rng, .106, .041, 400, 3610, .009), .21)
        put(y, .116, metal(rng, .889), .83)
        put(y, .119, tap(rng, 289, .018), .53)
    elif name == 'Card':
        y = zeros(.425)
        put(y, .0, fabric(rng, .168, 1.86, True), .387)
        put(y, .069, tap(rng, 658, .017), .345)
        put(y, .104, fabric(rng, .226, 1.26, True), .47)
        put(y, .211, noise_hit(rng, .14, .018, 1670, 6990), .33)
    elif name == 'Pour':
        y = poured(rng)
    elif name == 'Glass':
        y = zeros(1.07)
        put(y, .0, glass(rng, .927))
        put(y, .032, glass(rng, 1.123), .53)
        put(y, .148, noise_hit(rng, .28, .069, 134, 1060, .005), .089)
    elif name == 'Clack':
        y = zeros(.33)
        put(y, .0, wood(rng, 2.63, .31), .64)
        put(y, .0, tap(rng, 510, .019), .49)
        put(y, .004, metal(rng, 1.525), .41)
        put(y, .056, wood(rng, 2.94, .22), .51)
        put(y, .089, wood(rng, 3.54, .18), .31)
    elif name == 'Camera':
        y = shutter(rng)
    elif name == 'Radio':
        y = zeros(.559)
        put(y, .0, metal(rng, .779), .59)
        put(y, .018, noise_hit(rng, .16, .041, 710, 3460, .002, .48), .55)
        put(y, .032, noise_hit(rng, .323, .324, 373, 2950, .021, .73), .18)
        put(y, .267, tone(83, .125), .284)
        put(y, .333, noise_hit(rng, .18, .044, 811, 3760, .002, .35), .61)
        put(y, .384, metal(rng, .857), .43)
    elif name == 'Horn':
        return vessel(rng)
    elif name == 'Music':
        y = zeros(.62)
        t = time(.322)
        x = phase(np.interp(t, [0, .121, .245, .32], [172, 614, 121, 411]))
        scratch = np.tanh(.76 * np.sin(x) + .27 * np.sin(4 * x) + .22 * grain(rng, t, 1220, 3440))
        put(y, .041, scratch * gate(t, .023, .066), .53)
        put(y, .0, wood(rng, 1.99, .41), .5)
        for _ in range(27):
            put(y, rng.uniform(.012, .486), noise_hit(rng, .011, .0015, 670, 8000, .00038), rng.uniform(.19, .61))
    elif name == 'Arrival':
        y = zeros(1.57)
        for j, n in enumerate([53, 57, 60, 64, 67]):
            put(y, j * .048, nylon(rng, n, .67), .85)
            put(y, j * .058, keys(n, .9, True), .28)
        put(y, .3, glass(rng, .706), .162)
        return room(rng, y, .79, .41)
    elif name == 'Announce':
        y = zeros(1.32)
        put(y, .0, noise_hit(rng, .22, .051, 280, 2560, .006), .12)
        put(y, .042, tone(76, .72, .27))
        put(y, .301, tone(71, .91, .27), .88)
        return room(rng, y, .77, .35)
    elif name == 'Success':
        y = zeros(.632)
        for j, n in enumerate([69, 73, 76]):
            put(y, j * .063, tone(n, .46), .545)
            put(y, j * .063, nylon(rng, n, .13), .72)
    elif name == 'Denied':
        y = zeros(.364)
        put(y, .0, wood(rng, .903, .46), .59)
        put(y, .0, tone(53, .23, .33), .85)
        put(y, .087, tone(46, .27, .41), .81)
    elif name in ('Win', 'Loss'):
        return sting(rng, name == 'Win')
    elif name == 'Chat':
        return crowd(rng, True)
    elif name == 'Fabric':
        y = zeros(.633)
        put(y, .0, fabric(rng, .338, .765), .49)
        put(y, .179, fabric(rng, .374, 1.126), .39)
        for k in range(18):
            put(y, .167 + .0093 * k, noise_hit(rng, .029, .0042, 583, 3020, .0007), .55)
    else:
        raise KeyError(name)
    return room(rng, y, .27, .181)
