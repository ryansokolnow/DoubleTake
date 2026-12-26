"""Original seamless maps for the Nadine material set. Run with NumPy, SciPy and Pillow."""
from pathlib import Path

import numpy as np
from scipy.ndimage import map_coordinates
from PIL import Image


OUT = Path(__file__).parent / "Textures"
OUT.mkdir(exist_ok=True)
RNG = np.random.default_rng(9385904)


def grid(size):
    v, u = np.mgrid[:size, :size].astype(np.float32) / size
    return u, v


def noise(u, v, nx, ny=None):
    """Cubic interpolation on a torus avoids visible edge seams."""
    ny = ny or nx
    base = RNG.standard_normal((ny, nx), dtype=np.float32)
    return map_coordinates(base, [v * ny, u * nx], mode="grid-wrap", order=3)


def fbm(u, v, nx, ny, octaves=5, gain=0.54):
    return sum(gain**n * noise(u, v, nx << n, ny << n) for n in range(octaves))


def save(name, r, g, b):
    data = np.stack((r, g, b), axis=2)
    rgb = np.clip(np.rint(data), 0, 255).astype(np.uint8)
    path = OUT / (name + ".png")
    Image.fromarray(rgb).save(path)
    print(path.name, data.shape, rgb.mean(axis=(0, 1)), path.stat().st_size)


def teak():
    # Match the longitudinal quarter-sawn grain to deck planks, not a tiled plank layout.
    # The same map on the dark veneered walls is run vertically.
    u, v = grid(1024)
    bend = v + 0.010 * fbm(u, v, 3, 5, 4, 0.43) + 0.0012 * noise(u, v, 12, 15)
    ring = 2 * np.pi * (78 * bend + 0.72 * noise(u, v, 1, 13))
    growth = np.sin(ring) + 0.25 * np.sin(2 * ring + 0.86)
    latewood = (0.5 + 0.5 * np.cos(ring))**5
    streaks = fbm(u, bend, 3, 105, 4)
    drops = np.clip(noise(u, bend, 42, 290) - 0.25, 0, 1)**3
    broad = fbm(u, bend, 2, 12, 3, 0.61)
    g = np.clip(209 + 6 * growth + 10 * broad + 11 * streaks - 15 * latewood - 22 * drops +
                3 * RNG.standard_normal(u.shape), 122, 254)
    save("T_Teak", g + 8, g + broad, g - 9 + 3 * broad)


def canvas():
    # Interwoven warp and weft with thread variation. Neutral tint for fabric swatches.
    u, v = grid(512)
    warp = np.cos(2 * np.pi * (64 * u + 0.025 * noise(u, v, 64, 3)))
    weft = np.cos(2 * np.pi * (64 * v + 0.025 * noise(u, v, 3, 64)))
    phase = (np.cos(2 * np.pi * u * 32) * np.cos(2 * np.pi * v * 32)) * 0.5 + 0.5
    base = 219 + 17 * (warp * phase + weft * (1 - phase)) + 7 * np.maximum(warp, weft)
    n = base + 5 * fbm(u, v, 2, 32, 3) + 4 * fbm(u, v, 32, 2, 3)
    n += RNG.standard_normal(n.shape) * 6.3
    save("T_Canvas", n + 3, n + 1, n)


def marble():
    # Intersecting veins of different width and patina in pale travertine.
    u, v = grid(1024)
    s = u + 0.048 * fbm(u, v, 2, 2, 7, 0.51)
    t = v + 0.053 * fbm(u, v, 3, 2, 7, 0.51)
    front = (s + 0.75 * t)
    layer = noise(s, t, 4, 3) + 0.22 * noise(t, s, 7, 4) + 0.04 * noise(s, t, 25)
    layer += 0.04 * fbm(u, v, 15, 15, 6, 0.70)
    minor = noise(s, t, 11, 5) + 0.06 * fbm(u, v, 22, 22, 5, 0.70)
    variation = 7 * fbm(s, t, 5, 3, 7, 0.64) + 2.5 * RNG.standard_normal(front.shape)
    warm = 32 * np.exp(-(layer / 0.18)**2) + 42 * np.exp(-(layer / 0.037)**2)
    cool = 29 * np.exp(-(minor / 0.060)**2)
    base = 236 + variation
    save("T_Marble", base - 0.93 * warm - cool, base - warm - cool, base - 1.09 * warm - 0.75 * cool)


def ocean():
    # Layer directed wavelets with descending wavelength and a spread in wind angle.
    u, v = grid(512)
    slope_u = np.zeros_like(u)
    slope_v = np.zeros_like(v)
    for i in range(220):
        angle = RNG.normal(0.8, 0.5)
        wave = np.exp(RNG.uniform(np.log(1.5), np.log(98.)))
        freq_u = round(np.cos(angle) * wave)
        freq_v = round(np.sin(angle) * wave)
        offset = RNG.uniform(0, 2 * np.pi)
        strength = 0.028 * (wave / 12.)**-0.23
        slope = strength * np.sin(2 * np.pi * (u * freq_u + v * freq_v) + offset)
        slope_u += slope * np.cos(angle)
        slope_v += slope * np.sin(angle)
    scale = 127.5 / np.sqrt(1. + slope_u**2 + slope_v**2)
    save("T_Ocean_N", 127.5 + slope_u * scale, 127.5 + slope_v * scale, 127.5 + scale)


if __name__ == "__main__":
    teak()
    canvas()
    marble()
    ocean()
