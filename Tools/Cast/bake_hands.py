"""Derive mirrored hand geometry and two-bone weights from MakeHuman CC0 data.

The whole library is optional at runtime. Only packed positions, normals, tints,
two skin influences and a second, reduced index set are embedded in the game.
"""
import argparse
import gzip
import heapq
import json
from pathlib import Path
import tempfile

import numpy as np
from PIL import Image

from bake_faces import ROOT, mesh, sample_colors, source


def unit(vec):
    return vec / np.maximum(1.e-7, np.linalg.norm(vec, axis=-1, keepdims=True))


def joint(groups, vertices, name):
    indices = np.unique(np.asarray(groups["joint-r-" + name])[:, :, 0])
    return vertices[indices].mean(axis=0)


def simplify(points, normals, triangles, weights, target=540):
    """Collapse short internal edges, preserving the wrist and finger webbing."""
    faces = [tuple(map(int, tri)) for tri in triangles]
    links = [set() for _ in points]
    for i, tri in enumerate(faces):
        for a in tri:
            links[a].add(i)

    def neighbours(i):
        return {v for f in links[i] for v in faces[f] if v != i}

    # Keep the exact endpoints along the opening of the wrist.
    boundary = {i for i in range(len(links)) if len(links[i]) != len(neighbours(i))}
    edges = []

    def push(a, b):
        if a in boundary or b in boundary:
            return
        length = np.linalg.norm(points[a]-points[b])
        angle = 1-np.dot(normals[a], normals[b])
        change = np.sum(np.abs(weights[a]-weights[b]))
        cost = length*(1.+angle*2.5+change*.42)
        heapq.heappush(edges, (round(cost*1.e6), min(a,b), max(a,b)))

    for a in range(len(points)):
        for b in neighbours(a):
            if b > a:
                push(a,b)

    active = len(points)
    while active > target and edges:
        _, a, b = heapq.heappop(edges)
        if len(links[a] & links[b]) != 2 or len(neighbours(a) & neighbours(b)) != 2:
            continue
        if len(links[a]) > len(links[b]):
            a,b = b,a
        # Reject an edge if the collapse turns over a neighbouring face.
        possible = True
        for i in links[a] - links[b]:
            u,v = [p for p in faces[i] if p != a]
            edge = points[v]-points[u]
            normal = np.cross(points[a]-points[u],edge)
            moved = np.cross(points[b]-points[u],edge)
            if np.dot(normal,moved) < .18*np.dot(normal,normal):
                possible = False
                break
        if not possible:
            continue
        for i in list(links[a]):
            if i in links[b]:
                for k in faces[i]:
                    links[k].discard(i)
                faces[i] = None
            else:
                faces[i] = tuple(b if k == a else k for k in faces[i])
                links[b].add(i)
        links[a].clear()
        active -= 1
        for q in neighbours(b):
            push(q,b)
    distant = np.array([f for f in faces if f is not None])
    keep, compact = np.unique(distant, return_inverse=True)
    assert len(keep) == active == target
    return keep, compact.reshape((-1,3))


def hand(cache):
    vertices, texcoords, groups = mesh(cache)
    # Canonical open palm, with +X going toward the fingers and +Z toward
    # the index finger. Each character uses its own size and skin colours.
    offsets = np.loadtxt(gzip.decompress(source(cache, "caucasian-male-young.target.gz")
                                         .read()).splitlines())
    vertices[offsets[:,0].astype(int)] += offsets[:,1:]
    vertices = vertices[:,[2,0,1]] * [10,-10,10]
    vertices -= joint(groups,vertices,"hand")
    digits = np.array([[joint(groups,vertices,f"finger-{d}-{j}") for j in range(1,5)]
                       for d in (2,3,4,5,1)])
    x = unit(digits[1,0]+digits[2,0])
    y = unit(np.cross(digits[0,0]-digits[3,0],x))
    basis = np.stack((x,y,np.cross(x,y))).T
    vertices = vertices @ basis
    digits = digits @ basis
    body = np.asarray(groups["body"])
    section = vertices[body[:,:,0]].mean(axis=1)
    pick = (section[:,0] >= -1.34) & (np.linalg.norm(section[:,1:],axis=1) < 12)
    faces = body[pick]
    indices = np.unique(faces[:,:,0])
    remap = np.full(len(vertices), -1)
    remap[indices] = np.arange(len(indices))
    quads = remap[faces[:,:,0]]
    triangles = np.concatenate([quads[:,[0,1,2]],quads[:,[0,2,3]]])
    points = vertices[indices]
    assert np.all(np.abs(points) < 23)
    with Image.open(source(cache,"young_caucasian_male.png")) as texture:
        colors = sample_colors(texcoords,faces,remap,[np.asarray(texture.convert("RGB"))])[0]
    shades = np.rint(np.clip(colors/colors.mean(axis=0)*128,70,183)).astype(int)
    a,b,c = points[triangles].transpose(1,0,2)
    normal = np.cross(c-a,b-a)
    normals = np.zeros_like(points)
    for i in range(3):
        np.add.at(normals,triangles[:,i],normal)
    normals = unit(normals)

    # Keep each point's two strongest influences. All metacarpal bones map to
    # the palm. Source bone numbering puts the thumb before the four fingers.
    rig = json.load(source(cache,"weights.default.json"))
    if rig["license"] != "CC0":
        raise ValueError("Expected MakeHuman core skin weight data")
    weights = np.zeros((len(points),16))
    for i,d in enumerate((2,3,4,5,1)):
        for j in range(3):
            for raw,amount in rig["weights"][f"finger{d}-{j+1}.R"]:
                k = remap[raw]
                if k >= 0:
                    weights[k,1+3*i+j] = amount
    weights[:,0] = np.maximum(0,1-weights.sum(axis=1))
    strongest = np.argsort(-weights,axis=1,kind="stable")[:,:2]
    active = np.take_along_axis(weights,strongest,axis=1)
    blend = np.rint(255*active[:,1]/active.sum(axis=1)).astype(int)

    # Bring each influence into a local joint frame. Scaling the longitudinal
    # axis independently preserves the silhouette at the distal joints.
    lengths = np.array([[3.35,2.34,1.88],[3.75,2.59,1.94],[3.48,2.53,1.88],
                        [2.69,1.97,1.58],[3.15,3.02,2.31]])
    local = np.zeros((len(points),16,3))
    local_normals = np.zeros_like(local)
    local[:,0] = points * [.808,.947,.86]
    local_normals[:,0] = normals
    for i in range(5):
        for j in range(3):
            start = digits[i,j]
            vector = digits[i,j+1]-start
            u = unit(vector)
            v = unit(np.array([-u[1],u[0],0]))
            if i == 4:
                v = v*np.cos(-1.02)+np.cross(u,v)*np.sin(-1.02)
            joint_basis = np.stack((u,v,np.cross(u,v))).T
            scale = np.array([lengths[i,j]/np.linalg.norm(vector),.92,.89])
            bone = i*3+j+1
            local[:,bone] = ((points-start) @ joint_basis) * scale
            local_normals[:,bone] = unit((normals @ joint_basis)/scale)

    select = (np.arange(len(points))[:,None],strongest)
    xyz = np.rint(local[select].reshape((-1,6))*1000).astype(int)
    axes = np.rint(local_normals[select].reshape((-1,6))*127).astype(int)
    assert np.abs(xyz).max() < 32768
    packed = np.column_stack([xyz,axes,shades,strongest,blend])
    low_indices,low_tris = simplify(points,normals,triangles,weights)
    print("Hand vertices",len(points),"triangles",len(triangles),
          "distant vertices",len(low_indices),"triangles",len(low_tris))
    return packed,triangles,low_indices,low_tris


def encode(cache):
    packed,triangles,low_indices,low_tris = hand(cache)
    lines = ["// Generated by Tools/Cast/bake_hands.py from CC0 MakeHuman system assets.",
             "// See Docs/Cast.md for provenance and regeneration instructions.",
             "struct FHandPoint",
             "{",
             "    short A[3], B[3];",
             "    signed char N[3], M[3];",
             "    unsigned char R, G, Bc, JointA, JointB, Weight;",
             "};",
             "constexpr FHandPoint Palm[] = {"]
    for row in packed:
        fields = ["{" + ",".join(map(str,row[i:i+3])) + "}" for i in range(0,12,3)]
        lines.append("    {" + ",".join(fields+list(map(str,row[12:]))) + "},")
    lines.append("};")
    for name,expr in (("HandTriangles",triangles),("HandSubset",low_indices),
                      ("DistantHandTriangles",low_tris)):
        lines.append("constexpr unsigned short " + name + "[] = {")
        values=expr.flatten()
        for i in range(0,len(values),24):
            lines.append("    " + ",".join(map(str,values[i:i+24])) + ",")
        lines.append("};")
    return "\n".join(lines)+"\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache",type=Path,help="Preserve optional local source cache")
    parser.add_argument("--check",action="store_true",help="Compare instead of replacing")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        cache = args.cache or Path(temp)
        cache.mkdir(parents=True,exist_ok=True)
        text = encode(cache)
    path = ROOT / "Source/DoubleTake/Cast/HandData.inl"
    if args.check:
        assert path.read_text() == text
    else:
        path.write_text(text)


if __name__ == "__main__":
    main()
