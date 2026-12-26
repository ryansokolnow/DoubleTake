#!/usr/bin/env python3
"""Render or verify the original PCM library for the Nadine commandlet."""
from __future__ import annotations

import argparse
import hashlib
from pathlib import Path
import wave

import numpy as np

from dsp import SR, master, rms
from score import lounge
from effects import foley
from ambience import crowd, sea


DEST = Path(__file__).resolve().parent / 'Generated'
CUES = ('Tick Select Step Door Knock Latch Card Pour Glass Clack Camera Radio Horn Music '
        'Arrival Announce Success Denied Win Loss Chat Fabric Loop_Room Loop_Sea Loop_Music1 Loop_Music2').split()


def render(name):
    # A stable seed per cue keeps selective regeneration sample-identical.
    key = hashlib.sha256(('Nadine-party-' + name).encode('ascii')).digest()[:8]
    rng = np.random.default_rng(int.from_bytes(key, 'little'))
    if name.startswith('Loop_Music'):
        return master(lounge(rng, name.endswith('2')), -3.3, .239, True)
    if name == 'Loop_Room':
        return master(crowd(rng), -5.4, .193, True, 107)
    if name == 'Loop_Sea':
        return master(sea(rng), -5.4, .168, True, 42)
    return master(foley(rng, name), -4.4, .132 if name in ('Step', 'Tick') else .175)


def write(name):
    pcm = render(name)
    assert np.all(np.isfinite(pcm))
    tmp = DEST / (name + '.pending')
    with wave.open(str(tmp), 'wb') as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(SR)
        f.writeframes(np.rint(pcm * 32767.).astype('<i2').tobytes())
    tmp.replace(DEST / (name + '.wav'))


def inspect(name):
    with wave.open(str(DEST / (name + '.wav')), 'rb') as f:
        assert (f.getnchannels(), f.getsampwidth(), f.getframerate(), f.getcomptype()) == (1, 2, SR, 'NONE')
        raw = f.readframes(f.getnframes())
    pcm = np.frombuffer(raw, dtype='<i2').astype(np.float64) / 32768.
    seconds = len(pcm) / SR
    peak = 20 * np.log10(np.max(np.abs(pcm)))
    avg = 20 * np.log10(rms(pcm))
    gap = abs(pcm[0] - pcm[-1])
    assert -6.01 < peak < -1.99 and avg > -39 and np.abs(np.mean(pcm)) < .008
    if name.startswith('Loop_'):
        assert 12. <= seconds <= 32.
        assert gap == 0
        # Check energy and slew either side of the seam too. Equality of the
        # first and last samples alone would not catch a drop-out or a click.
        seam = np.r_[pcm[-SR // 100:], pcm[:SR // 100]]
        assert rms(seam) > .08 * rms(pcm)
        assert np.max(np.abs(np.diff(seam))) < 24 * rms(np.diff(pcm))
    else:
        assert pcm[0] == 0 and pcm[-1] == 0
    print(f'{name:14s} {seconds:7.3f} {peak:6.1f} {avg:6.1f} {gap:9.6f}  {hashlib.sha256(raw).hexdigest()[:12]}', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('cues', metavar='cue', nargs='*', help='optional subset of sound names without extensions')
    parser.add_argument('--verify', action='store_true', help='only read and verify previously generated PCM')
    args = parser.parse_args()
    DEST.mkdir(exist_ok=True)
    targets = args.cues or CUES
    if not set(targets).issubset(CUES):
        parser.error('Unknown sound names')
    print('cue              seconds   peak    rms      seam  PCM digest')
    for cue in targets:
        if not args.verify:
            write(cue)
        inspect(cue)
    if not args.cues:
        assert {p.stem for p in DEST.glob('*.wav')} == set(CUES)
