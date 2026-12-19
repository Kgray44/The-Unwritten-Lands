"""Separate optional display of the accepted Whortle bush. Never edits Lowbush."""
from pathlib import Path
import json
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Lowbush as berry
import ValeAudit as audit
import ValeAuthor
from ValeGeometry import GOLD, add, along, noise, ray, right, shaft, strip, sub, STEM

HABITS = {"WhortleFull": berry.HABITS["Whortle"]}
MATERIAL, SIZES = berry.MATERIAL, berry.SIZES
RECEIPT = Path(__file__).with_name("WhortleFull.json")


def path(name):
    if name not in HABITS:
        raise KeyError(name)
    return berry.ROOT+"/SM_Lowbush_"+name


def model(name, tier):
    if name not in HABITS:
        raise KeyError(name)
    mesh = berry.model("Whortle", tier)
    arms = [(p, w) for tag, p, w in mesh.anchors if tag=="cane"]
    audit.require(len(arms)==25, 'original cane layout')
    # Continue from the second joint on each of five existing canes.
    # The extra limbs have lower terminal height than the upright leaders.
    for i in range(5):
        start, parent_weight = arms[5*i+1]
        a = i*GOLD+noise(5301, i, 2)*.56+1.39
        forks, hinges = [start], [parent_weight]
        for j in range(1, 4):
            t = j/3
            q = add(start, ray(a+.33*(1.-t), (10.8+.93*noise(5711, i, 1))*t,
                               (1.36+1.25*noise(5711, i, 2))*t*(1.85-.85*t)))
            w = parent_weight+.54*t
            forks.append(q)
            hinges.append(w)
            mesh.marker("side", q, w)
            b = a+(-1.25 if j==1 else 1.44 if j==2 else -.29)
            path, weights = [q], [w]
            for k in range(1, 6):
                f = k*.2
                p = add(q, ray(b, f*3.6, f*f*1.85))
                z = w+(1.-w)*.69*f
                mesh.marker("leaf", p, z)
                if (tier==3 and (k<4 if j==3 else k!=3)) or (tier==2 and k<3):
                    continue
                path.append(p)
                weights.append(z)
                turn = b+(-1 if k%2 else 1)*(1.55-.84*f+.56*noise(5312, 5*j+i, k))
                begin = len(mesh.points)
                berry.blade(mesh, p, turn, 2000+24*i+j*6+k, f, z)
                for index in range(begin, len(mesh.points)):
                    mesh.points[index] = along(p, sub(mesh.points[index], p), 1.45)
            if tier==3:
                # At distance keep a leaf on both inner shoots. A tapered
                # two-sided petiole reaches the exact last attachment at
                # no extra triangle cost over the outer-only trial.
                widths = [.12, .078, .045] if j==3 else [.12, 0.]
                strip(mesh, path, widths, right(b), berry.GREEN, weights, STEM, keel=0.)
            else:
                shaft(mesh, path, .12, berry.GREEN, weights, .37, 3)
        shaft(mesh, forks, .25, berry.WOOD, hinges, .35, 4 if tier<2 else 3)
    return mesh


def profile(name, levels):
    row = audit.describe(name, levels, sys.modules[__name__])
    audit.require(row["supportCm"] <= 5 and row["buriedCm"] >= 7.6, "new support")
    audit.require(row["tiltedRadiusCm"] <= 30 and 30.*audit.MAX_SCALE < 44., "new clearance")
    return row


def measure():
    levels = [model("WhortleFull", tier) for tier in range(4)]
    return dict(revision=1, material=MATERIAL, materialSha256=audit.MATERIAL_SHA, screenSizes=SIZES,
                xyScale=[audit.MIN_SCALE, audit.MAX_SCALE], heightRatio=[audit.MIN_HEIGHT_RATIO, audit.MAX_HEIGHT_RATIO],
                maxGrade=audit.MAX_GRADE, pivotCm=list(audit.PIVOT), forms=[profile("WhortleFull", levels)])


def selection(line):
    return ValeAuthor.request(line, sys.modules[__name__], "-whortlefull", "-whortlefullforms=")


if __name__ == "__main__":
    if sys.argv[1:] == ["--emit"]:
        print(audit.encoded(measure()), end="")
    elif sys.argv[1:] == ["--test"]:
        audit.require(json.loads(RECEIPT.read_text(encoding="utf-8")) == measure(), "recipe drift")
        print("PASS WhortleFull")
    else:
        raise SystemExit("WhortleFull.py [--test | --emit]")
