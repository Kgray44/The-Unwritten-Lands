"""Subpixel tissue coverage on exported 118 plants. NumPy, no image inputs.
Screen-space samples include self-occlusion but omit the environment, lighting,
TAA, dynamic wind, camera bob, live visibility, shadows and exposure.
"""
import csv
from functools import lru_cache
from pathlib import Path
import sys
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere"))
import Vale
import ValeGeometry as geom

# LogCharacterMovement at the two screenshot frames. Assume eye 64 cm
# above centre and horizontal 90-degree FOV along +X for this diagnostic.
EYES = {11: (32.18854, 0., 10.15285+.64), 14: (43.47604, 0., 8.66845+.64)}
SUB = 8


@lru_cache(maxsize=32)
def model(code, tier, recipe):
    return recipe(list(Vale.HABITS)[code-501], tier)


def project(row, mesh, eye):
    up = np.array([row["Nx"], row["Ny"], row["Nz"]])
    right = np.cross(up, [row["Hx"], row["Hy"], 0.])
    right /= np.linalg.norm(right)
    axes = np.array([np.cross(right, up), right, up])
    xyz = np.array(mesh.points)*[row["Size"], row["Size"], row["Tall"]] @ axes*.01
    xyz += [row["X"], row["Y"], row["Z"]]
    xyz -= eye
    assert xyz[:, 0].min() > .1
    depth = 1./xyz[:, 0]
    return np.stack([640.+640.*xyz[:, 1]*depth, 360.-640.*xyz[:, 2]*depth, depth], axis=1)


def coverage(row, mesh, eye, sample=None, *, projection=project, tissue=None, sub=SUB, surface=None):
    """Winner at each subpixel by reciprocal depth. Work per chunk is
    bounded by the selected triangles and their projected boxes.
    """
    if tissue is None:
        tissue = (geom.PINNA, geom.FERTILE) if row["Code"] < 505 else (geom.PETAL,)
    points = projection(row, mesh, eye)
    faces = np.asarray(mesh.faces)
    tags = np.isin(np.asarray(mesh.uv1)[:, 0].astype(int), tissue)
    target = tags[faces[:, 0]]
    assert target.any()
    lo = np.maximum([0, 0], np.floor(points[tags, :2].min(axis=0)).astype(int))
    hi = np.minimum([1280, 720], np.ceil(points[tags, :2].max(axis=0)).astype(int))
    width, height = hi-lo
    if width <= 0 or height <= 0:
        return None
    window = points[faces].copy()
    window[:, :, :2] = (window[:, :, :2]-lo)*sub
    a, b = np.maximum(0, np.floor(window[:, :, :2].min(axis=1)).astype(int)), np.minimum(
        (hi-lo)*sub, np.ceil(window[:, :, :2].max(axis=1)).astype(int))
    depth = np.zeros((height*sub, width*sub), dtype=float)
    visible = np.zeros_like(depth)
    if sample is not None:
        colors = np.asarray(mesh.colors)[:, :3]
        ink = np.zeros(depth.shape+(3,))
    for start in range(0, len(faces), 128):
        end = min(start+128, len(faces))
        size = np.maximum(0, b[start:end]-a[start:end])
        cells = size[:, 0]*size[:, 1]
        idx = np.repeat(np.arange(start, end), cells)
        if not len(idx):
            continue
        ordinal = np.arange(len(idx))-np.repeat(cells.cumsum()-cells, cells)
        x = a[idx, 0]+ordinal % (b[idx, 0]-a[idx, 0])
        y = a[idx, 1]+ordinal // (b[idx, 0]-a[idx, 0])
        p, q, r = window[idx].transpose(1, 2, 0)
        u, v = q-p, r-p
        dx, dy = x+.5-p[0], y+.5-p[1]
        det = u[0]*v[1]-v[0]*u[1]
        keep = np.abs(det)>1.e-12
        s = (dx*v[1]-dy*v[0])/np.where(keep, det, 1.)
        t = (dy*u[0]-dx*u[1])/np.where(keep, det, 1.)
        keep &= (s >= 0.) & (t >= 0.) & (s+t <= 1.)
        z = p[2]+u[2]*s+v[2]*t
        for grid, passed in ((depth, keep), (visible, keep & target[idx])):
            np.maximum.at(grid, (y[passed], x[passed]), z[passed])
        if sample is not None:
            # Perspective-correct pigment at the frontmost tissue. Discard
            # any fragment hidden by the plant itself after all chunks.
            hit = keep & target[idx] & (z == visible[y, x])
            weights = np.stack((1.-s[hit]-t[hit], s[hit], t[hit]), axis=1)
            weights *= window[idx[hit], :, 2]/z[hit, None]
            ink[y[hit], x[hit]] = (weights[:, :, None]*colors[faces[idx[hit]]]).sum(axis=1)
    mask = (depth > 0.) & (visible == depth)
    if surface is not None:
        mask &= surface(depth, lo, sub, eye)
    pixels = mask.reshape(height, sub, width, sub).mean(axis=(1, 3))
    if sample is not None:
        premultiplied = (mask[:, :, None]*ink).reshape(height, sub, width, sub, 3).mean(axis=(1, 3))
        sample(lo, pixels, premultiplied)
    return float(pixels.sum()), int((pixels>=.5).sum()), float(pixels.max())


def samples(source):
    with source.open(encoding="ascii", newline="") as file:
        for raw in csv.DictReader(file):
            row = {k: float(v) for k, v in raw.items()}
            code = int(row["Code"])
            row["Code"] = code
            if code == 502 and 36. < row["X"] < 37. and 1. < row["Y"] < 3.:
                yield 11, row
            if code in (506, 509) and 60. < row["X"] < 64. and 10. < row["Y"] < 13.:
                for frame in EYES:
                    yield frame, row


def test(source, recipe=Vale.model):
    output = {}
    for frame, row in samples(source):
        code = row["Code"]
        results = [coverage(row, model(code, level, recipe), EYES[frame]) for level in range(4)]
        assert all(results)
        output[frame, code, row["X"]] = results
        print("%d %d (%.2f,%.2f)" % (frame, code, row["X"], row["Y"]),
              " ".join("%.2f/%d/%.2f" % r for r in results))
    assert len(output) == 6
    return output


if __name__ == "__main__":
    import ValeEdge
    if not __debug__:
        raise RuntimeError("enable assertions")
    print("frame code position then L0..L3 visible area / half-covered pixels / peak coverage")
    source = Path(sys.argv[1])
    original = test(source)
    print("Edge comparison")
    drift = test(source, ValeEdge.model)
    for key, levels in drift.items():
        base = original[key]
        assert levels[0] == base[0]
        if key[1] == 502:
            assert abs(levels[1][0]/levels[0][0]-1.) < .025
        else:
            assert levels[3][0] > base[3][0]*1.45
            assert levels[2][0] >= base[2][0]
    print("PASS same near geometry, projected L1 fern stability and L3 petal gains")
