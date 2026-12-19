"""118 D/E actual-frame readback and a geometry-only low branch trial.
Use Grove.csv from GroveLook.cpp, optionally followed by the BookRoute D
and E WindowsEditor screenshot directories. Does not author or edit assets.
"""
import csv
import json
from pathlib import Path
import sys
import numpy as np

import ValeVisibility as mask
import Lowbush as berry
from ValeGeometry import GOLD, LEAF, FERTILE, add, along, noise, ray, shaft, sub


def image_counts(folder):
    from PIL import Image

    def green(box):
        r, g, b = box.transpose(2, 0, 1)
        return int(((g>=r) & (g-b>14)).sum())

    def dark(box):
        return int((box.max(axis=2)<45).sum())

    for frame in (14, 19, 20, 29, 30):
        with Image.open(folder/("ScreenShot%05d.png" % frame)) as shot:
            assert shot.size == (1280, 720)
            im = np.array(shot, dtype=np.int16)[:, :, :3]
        if frame == 14:
            print(frame, "shoulder green", green(im[530:618, 980:1090]),
                  "trail dark", dark(im[685:720, 622:667]))
        elif frame in (19, 20):
            print(frame, "Grove green", green(im[55:682, 44:815]))
        else:
            print(frame, "Pool dark", dark(im[9:63, 516:629]), dark(im[96:152, 1166:1260]))


def study(tier):
    mesh = berry.model("Whortle", tier)
    arms = [(p, w) for tag, p, w in mesh.anchors if tag=="cane"]
    assert len(arms)==25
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
                if (tier==3 and (j!=3 or k<4)) or (tier==2 and k<3):
                    continue
                path.append(p)
                weights.append(z)
                turn = b+(-1 if k%2 else 1)*(1.55-.84*f+.56*noise(5312, 5*j+i, k))
                begin = len(mesh.points)
                berry.blade(mesh, p, turn, 2000+24*i+j*6+k, f, z)
                for index in range(begin, len(mesh.points)):
                    mesh.points[index] = along(p, sub(mesh.points[index], p), 1.45)
            if len(path)>1:
                shaft(mesh, path, .12, berry.GREEN, weights, .37, 3)
        shaft(mesh, forks, .25, berry.WOOD, hinges, .35, 4 if tier<2 else 3)
    return mesh


def project(row, mesh, eye):
    up = np.array([row["Nx"], row["Ny"], row["Nz"]])
    right = np.cross(up, [row["Hx"], row["Hy"], 0.])
    right /= np.linalg.norm(right)
    axes = np.array([np.cross(right, up), right, up])
    xyz = np.array(mesh.points)*[row["Size"], row["Size"], row["Tall"]] @ axes*.01
    xyz += [row["X"], row["Y"], row["Z"]]
    xyz -= eye[:3]
    p, y = np.radians(eye[3:5])
    cp, cy, sp, sy = np.cos(p), np.cos(y), np.sin(p), np.sin(y)
    view = np.array([[cp*cy, cp*sy, sp], [-sy, cy, 0], [-sp*cy, -sp*sy, cp]])
    a, b, c = (xyz@view.T).T
    assert a.min() > .1
    f = 640/np.tan(np.radians(eye[5]*.5))
    return np.stack([640.+f*b/a, 360.-f*c/a, 1./a], axis=1)


def test(path):
    with path.open(encoding="ascii", newline="") as stream:
        roots = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(stream)]
    assert len(roots)==1887
    old = [berry.model("Whortle", i) for i in range(4)]
    fuller = [study(i) for i in range(4)]
    for a, b in zip(old, fuller):
        assert a.buried == b.buried and a.points == b.points[:len(a.points)]
    base, extra = (berry.profile("Whortle", group) for group in (old, fuller))
    stock = json.loads(berry.RECEIPT.read_text(encoding="utf-8"))
    assert base == next(f for f in stock["forms"] if f["name"]=="Whortle")
    assert extra["extensionCm"] == [8, 8, 5]
    assert extra["triangles"] == [6594, 4194, 1285, 600]
    for field in ("tiltedRadiusCm", "rootRadiusCm", "supportCm", "buriedCm"):
        assert extra[field] == base[field]
    print("offline triangles and extension", extra["triangles"], extra["extensionCm"])
    cases = [
        ("Grove", -268.06378, -180.42642, (-269.132, -180.4811, 35.3, -53.791, 23.025, 83), 2),
        ("Shoulder", 49.09466, 3.46731, (*mask.EYES[14], 0., 0., 90), 8)
    ]
    for name, x, y, eye, subgrid in cases:
        row, = [r for r in roots if abs(r["X"]-x)<.001 and abs(r["Y"]-y)<.001]
        for tier in range(4):
            areas = [mask.coverage(row, group[tier], eye, projection=project,
                                   tissue=(LEAF, FERTILE), sub=subgrid)[0] for group in (old, fuller)]
            print(name, tier, "area %.2f -> %.2f" % tuple(areas))
            assert areas[1]>areas[0]*1.35


if __name__ == "__main__":
    if not __debug__ or len(sys.argv) not in (2, 4):
        raise SystemExit("WhortleStudy.py Grove.csv [RoamD-images RoamE-images]")
    test(Path(sys.argv[1]))
    for arg in sys.argv[2:]:
        image_counts(Path(arg))
