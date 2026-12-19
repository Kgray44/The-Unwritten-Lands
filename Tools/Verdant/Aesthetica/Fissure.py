"""Original weathered cliff section. Heights in metres, no directional light.
Run once outside the editor. NumPy only, wrapping at the 24 m square edges.
"""
from hashlib import sha256
import json
from pathlib import Path
import struct

import numpy as np

if __package__:
    from . import Bake
else:
    import Bake

SEED = 508237
SPAN = 24.
NAME = "T_Fissure_Field.tga"


def plates(tile, u, v, columns, rows):
    """Eroded intersecting planes. Break length depends on local strength.
    Compress across bedding. Use the two closest irregular fracture centres
    to soften partings without outlining every block in dark mortar.
    """
    table = tile.rng.uniform(-1., 1., (rows, columns, 5)).astype(np.float32)
    x, y = u*columns, v*rows
    i, j = np.floor(x).astype(np.int32), np.floor(y).astype(np.int32)
    x -= i
    y -= j
    first = np.full_like(x, 5.)
    second = first.copy()
    z = np.zeros_like(x)
    back = z.copy()
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            r = table[(j+b) % rows, (i+a) % columns]
            dx = x-(a+.5+.42*r[:, :, 0])
            dy = y-(b+.5+.42*r[:, :, 1])
            d = dx*dx+dy*dy
            plane = .82*r[:, :, 2]+dx*.61*r[:, :, 3]+dy*.74*r[:, :, 4]
            wins = d < first
            back = np.where(wins, z, np.where(d < second, plane, back))
            z = np.where(wins, plane, z)
            second = np.where(wins, first, np.minimum(second, d))
            first = np.minimum(first, d)
    gap = np.maximum(0., np.sqrt(second)-np.sqrt(first))
    fall = .5*(1.-Bake.smooth(0., .18, gap))
    bevel = Bake.mix(z, back, fall)
    joint = (1.-Bake.smooth(.004, .151, gap))*Bake.smooth(.15, 1.15, np.abs(z-back))
    return bevel, joint


def section(tile):
    f, smooth = tile.noise, Bake.smooth
    # Drift of bedding around stronger rock. Both projected charts use
    # Terra's dip. Joints die in coherent blocks instead of running through.
    broad, oxide, mid = f(4, 6), f(8, 13), f(21, 28)
    edge = .61*f(71, 88)+.39*f(193, 244)
    u = tile.u+.023*f(5, 3)+.007*f(11, 16)+.0023*mid+.0016*edge
    v = tile.v+.018*f(4, 5)+.0045*f(14, 9)+.0018*f(32, 21)+.0014*edge
    a, split = plates(tile, u, v, 5, 10)
    b, chip = plates(tile, u+.002*mid, v+.009*a, 11, 26)
    c, flake = plates(tile, u-.005*b, v+.003*b, 29, 49)
    fresh = smooth(-.44, .53, oxide+.43*mid-.34*a+.19*edge)
    shear = smooth(-.45, .46, broad+.57*mid-.27*oxide)
    fault = split*shear
    pit = chip*(.21+.79*fresh)
    # Parallel laminae break and taper inside the parted blocks. Use
    # different strengths and spacings in the fresh and oxidised patches.
    w = v+.0052*b+.007*a+.0012*mid
    folia = .62*f(9, 63, u, w)+.38*f(28, 149, u, w)
    grit = .56*f(91, 222, u, w)+.29*f(370)+.15*tile.grains()
    ledges = np.tanh(2.5*(.69*folia+.31*mid+.12*grit))
    # Intact planes, fractured faces, smaller stepped spalls and chip erosion.
    z = (.22*a+.108*b+.045*c+.119*broad+.043*mid+
         (.016+.043*fresh)*ledges+.011*edge+.005*grit
         -.119*fault-.054*pit-.017*flake)
    quartz = smooth(.38, .81, .78*folia-.24*oxide+.28*grit)
    tone = (.47+.14*a+.13*b+.072*c+.135*broad+.075*mid+.075*grit
            +.10*folia+.26*quartz-.098*fault-.083*pit)
    return z, Bake.sat(tone)


def pack(z, tone):
    # RG is the XY of a unit surface normal. B is relative mineral value.
    # Alpha stores ambient visibility from the local horizon at 4 radii.
    pitch = SPAN/z.shape[0]
    du, dv = [(np.roll(z,-1,k)-np.roll(z,1,k))/(2*pitch) for k in (1, 0)]
    inv = 1./np.sqrt(1.+du*du+dv*dv)
    shadow = np.zeros_like(z)
    for x,y in ((1,0), (0,1), (-1,0), (0,-1), (1,1), (1,-1), (-1,1), (-1,-1)):
        horizon = 0.
        for r in (1, 4, 14, 38):
            rise = (np.roll(z, (-y*r,-x*r), (0,1))-z)/(pitch*r)
            horizon = np.maximum(horizon, (rise-x*du-y*dv)*inv/(x*x+y*y)**.5)
        shadow += horizon/np.sqrt(1.+horizon*horizon)
    visibility = np.clip(1.-.123*shadow,.32,1.)
    rgba = np.stack((.5-.5*du*inv, .5-.5*dv*inv, tone, visibility),axis=-1)
    if not np.isfinite(rgba).all():
        raise ValueError("Invalid cliff field")
    return np.rint(255.*rgba).astype(np.uint8)


def bake():
    folder = Bake.DEST/"Escarpment"
    folder.mkdir(parents=True, exist_ok=False)
    tile = Bake.Tile(SEED)
    z, tone = section(tile)
    rgba = pack(z, tone)
    data = struct.pack("<BBB9xHHBB", 0, 0, 2, tile.n, tile.n, 32, 40) + rgba[:, :, [2,1,0,3]].tobytes()
    with (folder/NAME).open("xb") as f:
        f.write(data)
    info = {"name": NAME, "seed": SEED, "size_px": tile.n, "width_m": SPAN, "numpy": np.__version__,
            "fields": ["normal X", "normal Y", "linear mineral value", "ambient visibility"],
            "origin": "The Unwritten Lands, Verdant V4 original equations and height field, no external inputs",
            "bytes": len(data), "sha256": sha256(data).hexdigest(),
            "sources": {p.name: sha256(p.read_bytes().replace(b"\r", b"")).hexdigest()
                        for p in (Path(__file__), Path(Bake.__file__))}}
    with (folder/"bake.json").open("x", encoding="utf-8") as f:
        f.write(json.dumps(info, indent=2)+"\n")
    print(json.dumps(info))
    print("relief m", np.percentile(z,[5,50,95]), "channels", np.percentile(rgba,[5,50,95],axis=(0,1)))


if __name__ == "__main__":
    bake()
