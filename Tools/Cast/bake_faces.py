"""Rebuild the embedded head geometry from MakeHuman's CC0 system assets.

Optional offline tool, requiring Python 3.9, numpy and Pillow. The build itself
does not download data or depend on Python. See Docs/Cast.md for provenance.
"""
import argparse
import gzip
import hashlib
from io import BytesIO
from pathlib import Path
import tempfile
import urllib.request
import zipfile

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
REVISION = "30c159e4632ce72a6c0c6ec9650987cf432608cc"
SOURCE = f"https://raw.githubusercontent.com/makehumancommunity/mpfb2/{REVISION}/src/mpfb/data/"
PACK = ("https://files.makehumancommunity.org/asset_packs/"
        "makehuman_system_assets/makehuman_system_assets_cc0.zip")
PACK_SIZE = 280737770
VARIANTS = [(origin, style) for style in ("male", "female")
            for origin in ("caucasian", "asian", "african")]
CHECKSUMS = dict((name, digest) for digest, name in
                 (line.split() for line in (HERE / "sources.sha256").read_text().splitlines()))


def unpack_member(path):
    """Read the requested system asset alone, avoiding a 268 MiB download."""
    def part(a, b):
        request = urllib.request.Request(PACK, headers={"Range": f"bytes={a}-{b}"})
        with urllib.request.urlopen(request, timeout=60) as response:
            if response.status != 206:
                raise RuntimeError("Expected an HTTP byte range")
            return response.read()

    with tempfile.TemporaryFile() as archive:
        archive.seek(PACK_SIZE - 180000)
        archive.write(part(archive.tell(), PACK_SIZE - 1))
        with zipfile.ZipFile(archive) as package:
            entries = [e for e in package.infolist()
                       if e.filename.startswith("skins/" + path.stem + "/")
                       and e.filename.endswith(".png")]
            if len(entries) != 1:
                raise RuntimeError("Asset pack changed")
            entry, = entries
            archive.seek(entry.header_offset)
            archive.write(part(archive.tell(), archive.tell() + entry.compress_size + 255))
            return package.read(entry.filename)


def source(cache, name):
    path = cache / name
    if path.exists():
        data = path.read_bytes()
    else:
        if path.suffix == ".png":
            data = unpack_member(path)
        else:
            if name == "mpbase.obj":
                url = SOURCE + "3dobjs/base.obj"
            elif name == "weights.default.json":
                url = SOURCE + "rigs/standard/" + name
            elif "-eye-" in name or "-mouth-" in name:
                url = SOURCE + "targets/expression/units/" + name.replace("-", "/", 1)
            else:
                url = SOURCE + "targets/macrodetails/" + name
            with urllib.request.urlopen(url, timeout=60) as response:
                data = response.read()
    if hashlib.sha256(data).hexdigest() != CHECKSUMS[name]:
        raise RuntimeError(f"Contents of {name} have changed")
    if not path.exists():
        path.write_bytes(data)
    return BytesIO(data)


def mesh(cache):
    vertices, texcoords, groups = [], [], {}
    for line in source(cache, "mpbase.obj").read().decode().splitlines():
        words = line.split()
        if not words:
            continue
        if words[0] == 'v':
            vertices.append(list(map(float, words[1:])))
        if words[0] == 'vt':
            texcoords.append(list(map(float, words[1:])))
        if words[0] == 'g':
            group = groups.setdefault(words[1], [])
        if words[0] == 'f':
            group.append([[int(i) - 1 for i in corner.split('/')[:2]] for corner in words[1:]])

    return np.array(vertices), np.array(texcoords), groups


def sample_colors(texcoords, faces, remap, colors):
    # Shared normals and averaged color across UV seams.
    corners, uv_ids = faces.reshape((-1, 2)).T
    uv = texcoords[uv_ids]
    samples = []
    for texture in colors:
        h, w, _ = texture.shape
        xy = np.rint(np.array([uv[:, 0] * (w-1), (1-uv[:, 1]) * (h-1)])).astype(int)
        color = texture[xy[1], xy[0]].astype(float)
        average = np.zeros((int(remap.max())+1, 3))
        np.add.at(average, remap[corners], color)
        average /= np.bincount(remap[corners])[:, None]
        samples.append(average)
    return np.array(samples)


def anatomy(cache):
    vertices, texcoords, groups = mesh(cache)
    body = np.array(groups["body"])
    left = np.unique(np.array(groups["joint-l-eye"])[:, :, 0])
    right = np.unique(np.array(groups["joint-r-eye"])[:, :, 0])
    heads, eyes, colors = [], [], []
    for origin, style in VARIANTS:
        delta = np.loadtxt(gzip.decompress(source(cache, f"{origin}-{style}-young.target.gz")
                                          .read()).splitlines())
        pos = vertices.copy()
        pos[delta[:, 0].astype(int)] += delta[:, 1:]
        # Project into Unreal coordinates. OBJ winding now matches UE.
        pos = pos[:, [2, 0, 1]] * [10, -10, 10]
        pos -= (pos[left].mean(axis=0) + pos[right].mean(axis=0)) / 2
        eyes.append(pos[right, 1].mean())
        heads.append(pos)
        with Image.open(source(cache, f"young_{origin}_{style}.png")) as texture:
            colors.append(np.asarray(texture.convert("RGB")))

    # Only the head and a short neck join are kept. The game creates clothing,
    # limbs, hair, accessories, eyes and hands independently from swept curves.
    heads = np.array(heads)
    mask = heads.mean(axis=0)[body[:, :, 0], 2].mean(axis=1) >= -14
    faces = body[mask]
    indices = np.unique(faces[:, :, 0])
    remap = np.full(len(vertices), -1)
    remap[indices] = np.arange(len(indices))
    quads = remap[faces[:, :, 0]]
    triangles = np.concatenate([quads[:, [0, 1, 2]], quads[:, [0, 2, 3]]])
    assert triangles.max() < 65536 and triangles.min() == 0
    samples = sample_colors(texcoords, faces, remap, colors)
    # Apply small expression-unit motions in the same local basis. Restrict
    # offsets to the final head topology, excluding helper and marker vertices.
    expressions = {}
    units = {
        "Blink": [("eye-left-closure", 1.), ("eye-right-closure", 1.)],
        "Speech": [("mouth-open", .19), ("mouth-parling", .49)],
        "Smile": [("mouth-corner-puller", 1.)],
    }
    for action, weights in units.items():
        points = np.zeros((len(indices), 3, 3))
        for j, (origin, _) in enumerate(VARIANTS[:3]):
            for unit, strength in weights:
                delta = np.loadtxt(gzip.decompress(source(cache, f"{origin}-{unit}.target.gz")
                                                   .read()).splitlines())
                idx = remap[delta[:, 0].astype(int)]
                valid = idx >= 0
                points[idx[valid], j] += delta[valid][:, [3, 1, 2]] * [10, -10, 10] * strength
        expressions[action] = np.rint(points * 100).astype(int)
    return np.array(eyes), heads[:, indices], np.array(samples), triangles, expressions, remap[474]


def encode(cache):
    eyes, heads, samples, triangles, expressions, lips = anatomy(cache)
    data = np.concatenate([heads * 100, samples], axis=2)
    data = np.rint(data).astype(int)
    output = ["// Generated by Tools/Cast/bake_faces.py from CC0 MakeHuman system assets.",
              "// See Docs/Cast.md for source versions and attribution.",
              "struct FHeadPoint { short X, Y, Z; unsigned char R, G, B; };",
              "constexpr short EyeSpans[] = {" + ", ".join(str(round(x * 100)) for x in eyes) + "};",
              "constexpr FHeadPoint Faces[][{}] = {{".format(data.shape[1])]
    for group in data:
        output.append("    {")
        for i in range(0, len(group), 5):
            output.append("        " + "".join("{%d,%d,%d,%d,%d,%d}," % tuple(v)
                                           for v in group[i:i+5]))
        output.append("    },")
    output.append("};")
    output.append("constexpr unsigned short FaceTriangles[] = {")
    for i in range(0, len(triangles), 8):
        output.append("    " + "".join("%d,%d,%d," % tuple(v) for v in triangles[i:i+8]))
    output.append("};")
    output.append("struct FFaceDelta { unsigned short point; short offset[3][3]; };")
    output.append(f"inline constexpr unsigned short LipCentre = {lips};")
    for name, offsets in expressions.items():
        output.append("inline constexpr FFaceDelta " + name + "Deltas[] = {")
        for i in np.flatnonzero(np.any(offsets, axis=(1, 2))):
            points = ",".join("{%d,%d,%d}" % tuple(v) for v in offsets[i])
            output.append("    {%d,{%s}}," % (i, points))
        output.append("};")
    print("Head vertices", data.shape[1], "triangles", len(triangles))
    return "\n".join(output) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, help="Preserve optional local source cache")
    parser.add_argument("--check", action="store_true", help="Compare instead of replacing")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        cache = args.cache or Path(directory)
        cache.mkdir(parents=True, exist_ok=True)
        text = encode(cache)
    path = ROOT / "Source/DoubleTake/Cast/HeadData.inl"
    if args.check:
        assert text == path.read_text()
    else:
        path.write_text(text)


if __name__ == "__main__":
    main()
