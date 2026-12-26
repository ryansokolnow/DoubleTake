# Nadine sound sources

The cues in this directory were written for *The Imposters*. The renderer uses local NumPy arrays, impulse responses, oscillator banks and shaped noise. It reads no audio files, records no one and needs no network access. The chatter consists of wordless overlapping synthetic vowel sounds. Spoken dialogue stays in the game captions.

## Regenerate on the Mac

Run the following commands from the project root with Python 3 and NumPy available. The original render used Python 3.9.6 and NumPy 2.0.2.

```sh
python3 Tools/Sound/generate.py
python3 Tools/Sound/generate.py --verify
```

The script writes 26 32 kHz, mono, signed 16-bit PCM WAV files to `Tools/Sound/Generated/`. This folder is ignored by Git. The imported Unreal assets belong in `Content/Nadine/Audio/`. Use the project's NadineAssets commandlet with `-Audio` after editing or regenerating the sources. Build the Editor target before running the commandlet.

Each sound has its own seed. To rerender or inspect only selected cues, supply their names without the file extensions.

```sh
python3 Tools/Sound/generate.py Door Step
python3 Tools/Sound/generate.py --verify Door Step
```

## Score and sound design

| File | Duration | Content |
| --- | --- | --- |
| Loop_Music1 | 32.0 s | *Aperitivo*, 16 bars at 120 BPM. Four-on-the-floor kick, syncopated bass, electric piano, brass-like lead and a plucked answer |
| Loop_Music2 | 28.8 s | *Riva Notturna*, 12 bars at 100 BPM. Syncopated kick, brushed percussion, nylon-string melody and a flute reprise |
| Loop_Room | 24.0 s | Thirty overlapping vocal textures, distant glass and table sounds, synthetic room reflections |
| Loop_Sea | 25.0 s | Water against a hull, intermittent spray, low wash and a soft two-harmonic engine |

`score.py` contains the chord voicings, melodies, arrangement and synthesized instruments. `ambience.py` models airflow, water, glass and crowd texture. `effects.py` supplies the 22 short one-shots, including the shutter and film advance, teak steps, switch and latch noises, paper, pouring, radio, horn, announcement chime and outcome stings. `dsp.py` handles the mono mix, reflection returns, wraparound and mastering. The mix leaves headroom for Unreal's 3D attenuation and category gain.

## Checks

The verifier reads the written PCM, checks sample format, channel count, level, bias, loop length, boundary values, energy and slew around each loop point. The generator creates loop tails through circular mixing and applies a small correction near a natural zero crossing. The final raw PCM peaks fall between -5.4 and -3.3 dBFS. Every cue reproduced byte-for-byte in a second local in-memory render. The source cues and loop wraps were auditioned individually. Listen again in a packaged game to evaluate the actual receiver mix, spatial attenuation and codec seams on the target machine.
