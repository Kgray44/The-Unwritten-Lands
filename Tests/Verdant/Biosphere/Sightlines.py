"""Check the authored stock geometry around the V03 and V04 aim lines.

Run on Walk.exe manifest output only. No rendered visibility, editor
collision, camera control or motion is inferred from the envelopes.
"""
import csv
from functools import lru_cache
from math import cos, hypot, radians, sin, sqrt
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "Tools/Landscape"))
import Flora


@lru_cache(None)
def levels(name):
    return [Flora.model(name, level) for level in range(len(Flora.lod_sizes(name)))]


def radius(name, east, north, angle, width, height):
    # Project every authored LOD on the seated XY plane, as in Pose.
    # A cylinder encloses all triangles, including their interiors.
    nz = 1. / hypot(east, north, 1.)
    nx, ny = -east*nz, -north*nz
    c, s = cos(radians(angle)), sin(radians(angle))
    dot = c*nx + s*ny
    scale = width / sqrt(1.-dot*dot)
    reach = 0.
    for mesh in levels(name):
        for u, v, w in mesh.points:
            a, b = u*scale, v*scale
            h = w*height - a*dot
            reach = max(reach, hypot(a*c-b*nz*s+h*nx, a*s+b*nz*c+h*ny))
    # Reserve an extra sphere using both extensions in Author.py.
    # This is a conservative test margin, not measured displacement.
    return .01 * (reach + hypot(11., 11., 3.)*max(width, height, 1.))


def clearance(x, y, start, end, aim):
    # Valley.py uses a fixed aim and traverses the same arc in reverse.
    distances = []
    for step in range(97):
        t = 1.-abs(step-48)/48.
        a = start[0]+t*(end[0]-start[0])
        b = start[1]+t*(end[1]-start[1])
        u, v = aim[0]-a, aim[1]-b
        d = max(0., min(1., ((x-a)*u+(y-b)*v)/(u*u+v*v)))
        distances.append(hypot(x-a-d*u, y-b-d*v))
    return min(distances)


def check(path):
    areas = {"V03": ((-6.14, -16.93), (-9.47, -16.40), (-15.80, -14.70)),
             "V04": ((44.34, .57), (56.34, .57), (62.14, 1.77))}
    gaps = {key: [] for key in areas}
    counts = [0, 0]
    triangles = [[0, 0], [0, 0]]
    for row in csv.reader(path.read_text().splitlines()):
        if not row or row[0] not in ("bank", "plant"):
            continue
        bank = int(row[0] == "bank")
        name = row[2 if bank else 4]
        x, y, _, *pose = map(float, row[3:11] if bank else row[5:13])
        r = radius(name, *pose)
        counts[bank] += 1
        for index, tier in enumerate((0, -1)):
            triangles[bank][index] += len(levels(name)[tier].faces)
        for key, route in areas.items():
            gaps[key].append(clearance(x, y, *route) - r)
    assert counts == [216, 21]
    print("walk/bank roots", counts, "source triangles near/far", triangles)
    for key, values in gaps.items():
        print(key, "minimum padded XY clearance to aim line (m)", round(min(values), 4))
        assert min(values) > 0.


def check_meadow(path):
    target = (62.4438239, 1.64837832)     # 106-ResponseA and B retained pivot
    eye = (target[0], target[1]-2.28)
    sight, close, stem, route = [], [], [], []
    near = far = 0
    for row in csv.reader(path.read_text().splitlines()):
        if not row or row[0] != "meadow":
            continue
        name = row[2]
        x, y, _, *pose = map(float, row[3:11])
        r = radius(name, *pose)
        sight.append(clearance(x, y, (44.34, .57), (56.34, .57), (62.14, 1.77))-r)
        close.append(clearance(x, y, eye, eye, target)-r)
        route.append(abs(y)-r)
        stem.append(hypot(x-target[0], y-target[1])-r)
        near += len(levels(name)[0].faces)
        far += len(levels(name)[-1].faces)
    assert len(sight) == 59
    print("meadow triangles near/far", near, far)
    for label, gaps in (("V04", sight), ("52 degree close view", close),
                        ("original fireweed", stem), ("path axis", route)):
        print(label, "padded XY gap (m)", round(min(gaps), 4))
        assert min(gaps)>0.


if __name__ == "__main__":
    check(Path(sys.argv[1]))
    if len(sys.argv)>2:
        check_meadow(Path(sys.argv[2]))
