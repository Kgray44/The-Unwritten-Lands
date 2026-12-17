"""Host-side numerical checks on the cropped portrait bake. Requires numpy and Pillow.

These rays model a frontal orthographic close-up with point sampling. Run the
actual material and check LOD changes in a rendered Unreal session as well.
"""
import json
from collections import Counter
from pathlib import Path

import numpy as np
from PIL import Image

from EmbodimentTresses import append_locks

SOURCE = Path("Local/Anatomy")
ASSETS = Path("Content/UnwrittenLands/Characters/Portrait")


def aperture(side, points, faces, regions, uv, atlas):
    """Count pixels where the nearest non-masked triangle belongs to an eyeball."""
    ys = np.linspace(1.3, 4.8, 57) * side
    zs = np.linspace(3.0, 5.2, 39)
    y, z = np.meshgrid(ys, zs)
    depth = np.full(y.shape, 5.)
    visible = np.zeros(y.shape, bool)
    low = points[faces].min(axis=1)
    high = points[faces].max(axis=1)
    relevant = ((high[:, 0] >= 5) & (high[:, 1] >= y.min()) & (low[:, 1] <= y.max()) &
                (high[:, 2] >= z.min()) & (low[:, 2] <= z.max()))
    for tri in faces[relevant]:
        a, b, c = points[tri]
        dy, dz = y - a[1], z - a[2]
        _, by, bz = b - a
        _, cy, cz = c - a
        det = by*cz - bz*cy
        if abs(det) < 1.e-8:
            continue
        u = (dy*cz - dz*cy)/det
        v = (dz*by - dy*bz)/det
        x = a[0] + u*(b[0] - a[0]) + v*(c[0] - a[0])
        i, j = np.where((u >= 0) & (v >= 0) & (u + v <= 1) & (x > depth))
        if not len(i):
            continue
        corners = np.column_stack((1-u[i, j]-v[i, j], u[i, j], v[i, j]))
        tx, ty = ((corners @ uv[tri])*2048).astype(int).T
        keep = atlas[ty, tx, 3] >= .31*255
        i, j = i[keep], j[keep]
        depth[i, j] = x[i, j]
        visible[i, j] = regions[tri[0], 1] == 1
    return int(visible.sum())


def check_locks(vertices, faces, color, samples):
    """Check outward normals, UV opacity, buried roots and collar clearance."""
    lock = (color[:, 0] == 1) & (color[:, 2] == 1)
    assert lock.sum() == 5682 and lock[11438:].all()
    assert (samples[lock, 3] >= 250).all()
    x, y, z = vertices[lock].T
    # Quinn's reference head sits 10.32 cm above the neck attachment.
    # Check against the nominal top rim with and without the fitting pitch.
    margin = []
    for pitch in np.deg2rad([0., 8.]):
        forward = x*np.cos(pitch) - z*np.sin(pitch) + 1.23
        height = x*np.sin(pitch) + z*np.cos(pitch) + 10.32
        rim = 3.2 - 1.35*forward/np.hypot(forward, y)
        margin.append(float((height-rim).min()))
    assert min(margin) > .4
    fixed = lock & (color[:, 3] == 0)
    tips = lock & (color[:, 3] == 1)
    assert fixed.sum() == tips.sum() == 352 and z.min() < -6

    # Every root must sit under an existing bob triangle. Cast a ray from
    # the cranium through each pinned vertex and test barycentric inclusion.
    crown = np.array([0., 0., 5.])
    bob = (color[:, 0] == 1) & ~lock
    a, b, c = (vertices[faces[bob[faces[:, 0]]]] - crown).transpose(1, 0, 2)
    u, v = b-a, c-a
    normal = np.cross(u, v)
    plane = (normal*a).sum(axis=1)
    for ray in vertices[fixed] - crown:
        den = normal @ ray
        t = np.divide(plane, den, out=np.zeros_like(den), where=np.abs(den) > 1.e-12)
        hit = t > 1
        offset = t[hit, None]*ray - a[hit]
        n = normal[hit]
        area = (n*n).sum(axis=1)
        e = (n*np.cross(offset, v[hit])).sum(axis=1)
        f = (n*np.cross(u[hit], offset)).sum(axis=1)
        assert ((e >= 0) & (f >= 0) & (e+f <= area)).any(), ray
    print("Tresses", lock.sum(), "vertices,", len(faces)-18754,
          "triangles, collar margin", round(min(margin), 2), "cm")


def probe(data, atlas, layered):
    print("Layered cut" if layered else "Original cut")
    vertices, faces, normals, color, uv = (
        np.array(data[key]) for key in ("vertices", "faces", "normals", "colors", "uv"))
    assert (len(vertices), len(faces)) == ((17120, 25724) if layered else (11962, 19734))
    assert np.allclose(np.linalg.norm(normals, axis=1), 1, atol=1.e-4)
    assert len(np.unique(np.sort(faces, axis=1), axis=0)) == len(faces)
    edges = Counter(tuple(sorted((a, b))) for f in faces for a, b in zip(f, (f[1], f[2], f[0])))
    assert max(edges.values()) == 2
    assert np.array_equal(np.unique(faces), np.arange(len(vertices)))
    assert np.all((0 <= color) & (color <= 1)) and np.all((0 <= uv) & (uv < 1))
    if layered:
        tx, ty = (uv*2048).astype(int).T
        check_locks(vertices, faces, color, atlas[ty, tx])
        a, b, c = vertices[faces[18754:]].transpose(1, 0, 2)
        outward = np.cross(c-a, b-a)
        avg = normals[faces[18754:]].mean(axis=1)
        assert ((outward*avg).sum(axis=1) > 1.e-6).all()
    skin = color[:, :3].sum(axis=1) == 0
    tx, ty = (uv[skin]*2048).astype(int).T
    assert (atlas[ty, tx, 3] == 255).all()
    # Blank gutter separates accessory patches and cropped skin. A copied
    # full-body source would fill this area.
    assert not atlas[400:2000, 1100:1250].any()
    assert (color[color[:, 0] == 1, 3] > .2).sum() > 1000
    cases = {"open": (0, 0), "half": (.5, 0), "blink": (1, 0),
             "wind-left": (0, -2.5), "wind-right": (0, 2.5)}
    results = {}
    for key, (blink, wind) in cases.items():
        points = vertices.copy()
        points[:, 2] -= .93 * blink * color[:, 3] * (1 - color[:, 0])
        points[:, 1] += wind * color[:, 3] * color[:, 0]
        results[key] = np.array([aperture(side, points, faces, color, uv, atlas) for side in (-1, 1)])
        print(key, *results[key])
    assert min(results["open"]) > 350
    assert (results["open"] > results["half"]).all()
    assert (results["half"] > results["blink"]).all() and max(results["blink"]) < 10
    for case in ("wind-left", "wind-right"):
        assert (results[case] > .90 * results["open"]).all()
    # Same rigid rotations as the material. The eye surfaces must stay in
    # their sockets at both extremes, and closed lids still need to cover them.
    eyes = color[:, 1] > .9
    pivot = np.column_stack((np.full(eyes.sum(), 7.84), np.sign(vertices[eyes, 1])*3.046,
                             np.full(eyes.sum(), 4.119)))
    p = vertices[eyes] - pivot
    for yaw, pitch in [(-5., -3.84), (6., 4.8)]:
        a, b = np.deg2rad([yaw, pitch])
        x, y, z = p.T
        vx = np.cos(b)*x - np.sin(b)*z
        delta = np.column_stack((np.cos(a)*vx - np.sin(a)*y, np.sin(a)*vx + np.cos(a)*y,
                                 np.sin(b)*x + np.cos(b)*z))
        assert np.allclose(np.linalg.norm(p, axis=1), np.linalg.norm(delta, axis=1))
        points = vertices.copy()
        points[eyes] = delta+pivot
        opened = [aperture(side, points, faces, color, uv, atlas) for side in (-1, 1)]
        points[:, 2] -= .93*color[:, 3]*(1-color[:, 0])
        closed = [aperture(side, points, faces, color, uv, atlas) for side in (-1, 1)]
        print("gaze", yaw, pitch, "open", opened, "closed", closed)
        assert min(opened) > 350 and max(closed) < 10


def main():
    data = json.loads((SOURCE / "PortraitMesh.json").read_text(encoding="ascii"))
    atlas = np.asarray(Image.open(SOURCE / "T_WandererPortrait.png"))
    assert atlas.shape == (2048, 2048, 4)
    probe(data, atlas, False)
    # A triangular grid samples 45 locations per face. Confirm that all
    # discarded fragments belong to the invisible island at source resolution.
    from EmbodimentPortrait import remove_clear_shell
    v = np.asarray(data["uv"])*2048.
    eye = np.asarray(data["colors"])[:, 1] == 1
    hidden = eye & (v[:, 0] > 955) & (v[:, 1] > 810)
    faces = np.asarray(data["faces"])
    shell = v[faces[hidden[faces].all(axis=1)]]
    assert len(shell) == 980
    for j in range(9):
        for k in range(9-j):
            weights = [j/8., k/8., 1.-(k+j)/8.]
            tx, ty = np.einsum("ijk,j->ik", shell, weights).astype(int).T
            assert not np.any(atlas[ty, tx, 3])
    remove_clear_shell(data)
    print("Clear shell omitted", len(shell), "triangles")
    append_locks(data)
    probe(data, atlas, True)
    for asset in ASSETS.glob("*.uasset"):
        raw = asset.read_bytes().lower().replace(b"\0", b"").replace(b"\\", b"/")
        assert b":/users/" not in raw and b"base.obj" not in raw and b".target" not in raw, asset
        print("Checked embedded paths", asset.name)
    print("EMBODY_PORTRAIT_PROBE PASS")


if __name__ == "__main__":
    main()
