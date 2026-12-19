"""BronzeDrop 515 at the two 490d17ed AreteC foreground seats. Projection
is a measurement on geometry, with terrain and self occlusion only.
"""
from pathlib import Path
import sys
import numpy as np
import ValeVisibility as screen

sys.path.insert(0, str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere"))
import Vale
import ValeTiller
from ValeGeometry import BLADE, AWN

# InitialFloor::Captured after AreteFixture::Stage. Unrefined 4 m cell.
KEYS = "Code X Y Z Size Tall Nx Ny Nz Hx Hy".split()
SEATS = [
    (515, 49.07746809895844, 1.8309998560369152, 7.105347663276208, 1.0624760933814656, 0.9298695109533526, 0.12150694171883403, 0.037196002566983126, 0.9918934017862872, -0.9293759846617924, -0.3691345000591571),
    (515, 48.860132850675555, 2.697912853429576, 7.099461993788638, 1.0628123866139847, 1.245996771482147, 0.12150694171882362, 0.03719600256698702, 0.9918934017862883, 0.6797612101672693, 0.7334334987931281),
]
# Logged walking centres plus approximated first-person lead and height.
EYES = [(36.09104, 0., 10.19355), (39.85354, 0., 9.57587), (43.61604, 0., 9.41811)]


def above_ground(depth, lo, sub, eye):
    v, u = np.indices(depth.shape)
    d = 1./np.where(depth > 0., depth, 1.)
    a = (eye[0]+d-48.)*.25
    b = (lo[0]+(u+.5)/sub-640.)*d/2560.
    z = eye[2]+(360.-lo[1]-(v+.5)/sub)*d/640.
    assert np.all((depth == 0) | ((a >= 0.) & (a <= 1.) & (b >= 0.) & (b <= 1.)))
    return z > np.where(a+b <= 1., 7.31-.49*a-.15*b, 6.92+.24*(1.-a)-.10*(1.-b))


def area(row, mesh, eye, tag, crop):
    value = []
    def sample(lo, alpha, rgb):
        if crop:
            x, y = lo
            alpha = alpha[max(0, 575-y):max(0, 695-y), max(0, 770-x):max(0, 1020-x)]
        value.append(float(alpha.sum()))
    screen.coverage(row, mesh, eye, sample, tissue=(tag,), surface=above_ground)
    return value[0]


def check():
    for shot, eye in enumerate(EYES, 9):
        for tier in range(4):
            pair = np.zeros(2)
            for values in SEATS:
                r = dict(zip(KEYS, values, strict=True))
                assert r["Y"]-.47*r["Size"] > 1.06
                models = [library.model("BronzeDrop", tier) for library in (Vale, ValeTiller)]
                old, new = [area(r, m, eye, BLADE, shot == 11) for m in models]
                assert new > old*1.25
                head, other = [area(r, m, eye, AWN, False) for m in models]
                assert head > 0 and head == other
                pair += [old, new]
            print("frame=%d tier=%d blade_px2=%.1f -> %.1f" % (shot, tier, *pair))


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    check()
