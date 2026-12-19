"""Optional BronzeDrop tillers inside the signed 515 envelope. No placement."""
import json
from math import atan2, pi, sin
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Vale
import ValeAudit as audit
import ValeAuthor
from ValeGeometry import BLADE, add, mix, ray, noise, right, strip

MATERIAL, SIZES = Vale.MATERIAL, Vale.SIZES
HABITS = {"BronzeDrop": Vale.HABITS["BronzeDrop"]}
RECEIPT = Path(__file__).with_name("ValeTiller.json")


def path(name):
    if name not in HABITS:
        raise KeyError(name)
    return Vale.ROOT+"/SM_ValeTiller_"+name


def model(name, tier):
    h = HABITS[name]
    m = Vale.model(name, tier)
    row = (5, 3, 2, 2)[tier]
    count = (9, 5, 3, 2)[tier]
    # The original buried sections, hinges, midribs, terminal points and
    # two seed stalks persist. Far tiers carry more area on existing blades.
    for blade in range(h.count):
        k = m.buried[blade*row]
        for j in range(2, count+1):
            start = k+j*row
            centre = mix(m.points[start], m.points[start+row-1], .5)
            for v in range(start, start+row):
                m.points[v] = mix(centre, m.points[v], (1.24, 1.32, 2.12, 2.35)[tier])
    if tier >= 2:
        return m
    # Three unequal fans arise from basal leaf axils. Each daughter
    # begins at exactly the parent's hinge, including the wind weight.
    for blade, leaves in ((12, 5), (15, 3), (11, 4)):
        index = m.buried[blade*row]+row+row//2
        foot = m.points[index]
        angle = atan2(foot[1], foot[0])
        for j in range(leaves):
            i = 8*blade+j
            age = (j+.5)/leaves
            a = angle+(.42+.13*noise(h.seed, i, 6))*(j-(leaves-1)*.5)
            length = 16.+5.*age+2.*noise(h.seed, i, 3)
            height = (11.+5.*noise(h.seed, i, 5))*(1.-.42*age)
            tip = 3.+6.*(1.-age)
            width = .54+.19*noise(h.seed, i, 9)
            tint = mix(h.green, (.29, .16, .05), .08+.05*j if j != leaves-1 else .66)
            n = (6, 3)[tier]
            axis, widths, weights = [], [], []
            for k in range(n+1):
                t = k/n
                rise = height*sin(t*pi*.89)*(1.-t*.47)+tip*t*t
                axis.append(add(foot, ray(a+.15*t, length*t**1.45, rise)))
                widths.append(width*(.68+.32*sin(pi*t))*(1.-t**3) if k else 0.)
                weights.append(.84*t**1.36)
            start = len(m.points)
            strip(m, axis, widths, right(a), tint, weights, BLADE, 2 if not tier else 1,
                  .34 if not tier else 0., -.43 if j%2 else .47, .021, .03)
            audit.require(m.points[start] == foot and m.colors[start][3] == m.colors[index][3], "hinge")
    return m


def profile(name, levels):
    row = audit.describe(name, levels, sys.modules[__name__])
    prior = json.loads(audit.RECEIPT.read_text(encoding="utf-8"))["forms"][14]
    audit.require(prior["name"] == name, "expected code 515")
    for key in ("stemClass", "radiusCm", "rootRadiusCm", "supportCm", "buriedCm",
                "sweptRadiusCm", "tiltedRadiusCm", "extensionCm"):
        audit.require(row[key] == prior[key], key)
    for tier, mesh in enumerate(levels):
        base = Vale.model(name, tier)
        audit.require(audit.inspect_mesh(base) == prior["sha256"][tier], "base drift")
        audit.require(mesh.anchors == base.anchors and mesh.buried == base.buried, "anchor drift")
        audit.require(len(mesh.faces) <= len(base.faces)+(240, 48, 0, 0)[tier], "tier cost")
        for i, p in enumerate(base.points):
            if int(base.uv1[i][0]) != BLADE or base.colors[i][3] == 0.:
                audit.require(mesh.points[i] == p, "stalk or base moved")
    return row


def measure():
    record = json.loads(audit.RECEIPT.read_text(encoding="utf-8"))
    record["forms"] = [profile(name, [model(name, i) for i in range(4)]) for name in HABITS]
    return record


def selection(line):
    return ValeAuthor.request(line, sys.modules[__name__], "-valetiller", "-tillerforms=")


if __name__ == "__main__":
    if sys.argv[1:] == ["--emit"]:
        print(audit.encoded(measure()), end="")
    elif sys.argv[1:] == ["--test"]:
        audit.require(json.loads(RECEIPT.read_text(encoding="utf-8")) == measure(), "recipe drift")
        print("PASS BronzeDrop tillers, signed mounts and class 2 envelope")
    else:
        raise SystemExit("ValeTiller.py [--test | --emit]")
