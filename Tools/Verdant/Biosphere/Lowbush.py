"""Display-only pair for already admitted Wildwood bilberry and moss roots.
The branch and frond anchors are retained across all tiers.
No terrain, spawning, authority, visibility or placement decisions.
"""
from dataclasses import dataclass
from math import sin, tau
from pathlib import Path
import json
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from Copse import berry
from Vale import ROOT, MATERIAL
from ValeGeometry import (Mesh, LEAF, GOLD, add, along, mix, mul, noise, ray,
                          right, shaft, strip, unit)
import ValeAudit as audit
import ValeAuthor
import FeatherMat


@dataclass(frozen=True)
class Habit:
    habitat: str = "sheltered low heaths and woodland openings"
    stem_class: int = 1


HABITS = {"Whortle": Habit(), "FeatherMat": Habit("low irregular moss on damp ground", 0)}
SIZES = [1., .165, .072, .031]
RECEIPT = Path(__file__).with_name("Lowbush.json")
WOOD = (.135, .064, .031)
GREEN = (.038, .129, .043)


def path(name):
    if name not in HABITS:
        raise KeyError(name)
    return ROOT+"/SM_Lowbush_"+name


def blade(m, p, turn, key, age, hinge):
    """Asymmetric shallow cups. Warm new growth, occasional russet tips."""
    def rnd(n):
        return noise(5351, key, n)
    size = (3.22+1.64*rnd(1))*(1.-.26*age**3)
    spread = size*(.245+.115*rnd(2))*(1., 1.06, 1.13, 1.24)[m.lod]
    lift = -.55+.72*rnd(3)+age**3*.82
    pigment = mix(GREEN, (.175, .243, .039), age**4*(.35+.6*rnd(4)))
    if rnd(5) < .072:
        pigment = mix(pigment, (.231, .036, .012), .68)
    pigment = mul(pigment, .81+.41*rnd(6))
    steps = (8, 5, 3, 2)[m.lod]
    line, width, weights = [], [], []
    for i in range(steps+1):
        t = i/steps
        vein = turn+.42*(rnd(7)-.5)*t
        line.append(add(p, ray(vein, size*t, size*t*(lift+.84*(1.-t)))))
        broad = sin(.5*tau*max(0., (t-.14)/.86))**.62
        width.append(max(.039, spread*broad*(.86+.25*t)) if i<steps else 0.)
        weights.append(hinge+.32*t*(1.-hinge))
    strip(m, line, width, right(turn), pigment, weights, LEAF, (2, 2, 1, 1)[m.lod],
          keel=.14+.19*rnd(8), twist=.83*(rnd(9)-.5), rim=.046 if not m.lod else 0., fleck=.06)


def fruit(m, p, a, hinge, key):
    # Separate pendent fruit, each from a leaf axil on old wood.
    axis = unit(ray(a, .43, -1.))
    knee = add(p, ray(a, .81, -.31))
    base = along(knee, axis, .91)
    m.marker("pedicel", base, hinge)
    if m.lod < 2:
        shaft(m, [p, knee, base], .053, (.146, .088, .023), [hinge]*3, .71, 3)
        pigment = mix((.025, .043, .103), (.145, .205, .291), noise(5391, key, 1)*.51)
        berry(m, base, axis, .47+.18*noise(5391, key, 2), pigment, hinge)


def model(name, lod):
    if name not in HABITS or type(lod) is not int or not 0 <= lod < 4:
        raise ValueError("form or tier")
    if name == "FeatherMat":
        return FeatherMat.model(lod)
    m = Mesh(lod)
    # Older bowed stems and a pair of younger upright stems. Fixed limb
    # positions allow tier changes without jumping the terminal shoots.
    for i, (reach, height) in enumerate(((10., 8.), (3.5, 14.8), (7., 12.), (9.2, 8.5), (2., 15.5))):
        a = i*GOLD+noise(5301, i, 2)*.56
        base = ray(a, 1.1+noise(5301, i, 3))
        line = [add(base, (0., 0., -8.))]
        weights = [0.]
        for j in range(5):
            t = j/4.
            q = add(base, ray(a+.68*(noise(5301, i, 4)-.5)*t, reach*t**1.22,
                              2.7+height*t*(1.+(.96 if reach>10. else .35)*(1.-t))))
            q = along(q, right(a), sin(t*4.8)*1.37)
            lock = .56*t*t
            line.append(q)
            weights.append(lock)
            m.marker("cane", q, lock)
            if j<2:
                continue
            key = 10*i+j
            turn = a+(-1. if j==3 else 1.)*(.32 if j==4 else 1.57)+noise(5311, key, 0)*.57-.285
            shoot, hinges = [q], [lock]
            n = 6 if j==4 else 5
            for k in range(1, n+1):
                u = k/n
                twig = add(q, ray(turn+.26*u, (2.1 if j==4 else 4.1)*u, (4.2 if j==4 else 2.7)*u**1.41))
                w = lock+.67*u*(1.-lock)
                m.marker("spur", twig, w)
                side = turn+(-1. if k%2 else 1.)*(1.95-.95*u+.48*noise(5321, key, k))
                if (k==2 and j==3 and i!=1) or (k==3 and j==2 and i in (0, 2, 3)):
                    fruit(m, twig, side-.55, w, key)
                if (lod==3 and k<n-1) or (lod==2 and k<=2):
                    continue
                shoot.append(twig)
                hinges.append(w)
                blade(m, twig, side, 8*key+k, u, w)
            shaft(m, shoot, .117, mix(WOOD, GREEN, .55), hinges, .39, 4 if not lod else 3)
        shaft(m, line, .41 if reach>6. else .31, WOOD, weights, .22)
    return m


def profile(name, levels):
    row = audit.describe(name, levels, sys.modules[__name__])
    audit.require(row["supportCm"] <= 30 and row["buriedCm"] >= 5.6, "seat")
    audit.require(row["tiltedRadiusCm"]*audit.MAX_SCALE <= 44., "inherited stone clearance")
    return row


def measure():
    return dict(revision=1, material=MATERIAL, materialSha256=audit.MATERIAL_SHA, screenSizes=SIZES,
                xyScale=[audit.MIN_SCALE, audit.MAX_SCALE], heightRatio=[audit.MIN_HEIGHT_RATIO, audit.MAX_HEIGHT_RATIO],
                maxGrade=audit.MAX_GRADE, pivotCm=[0., 0., -8.],
                forms=[profile(name, [model(name, tier) for tier in range(4)]) for name in HABITS])


def selection(line):
    return ValeAuthor.request(line, sys.modules[__name__], "-lowbush", "-lowbushforms=")


if __name__ == "__main__":
    if sys.argv[1:] == ["--emit"]:
        print(audit.encoded(measure()), end="")
    elif sys.argv[1:] == ["--test"]:
        audit.require(json.loads(RECEIPT.read_text(encoding="utf-8")) == measure(), "recipe drift")
        print("PASS lowbush and moss tiers and original seat limits")
    else:
        raise SystemExit("Lowbush.py [--test | --emit]")
