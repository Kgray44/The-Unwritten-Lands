"""Geometry and authoring vetoes plus a direct check of M_HerbWind at full tilt."""
import json
import math
import os
from unittest.mock import patch

import Vale
import ValeAudit as audit
import ValeAuthor as author


def reject(fn, *args):
    try:
        fn(*args)
    except (ValueError, KeyError, InterruptedError):
        return
    raise AssertionError("missing veto")


def controls():
    valid = "-ValeHerbs -unattended -RenderOffscreen"
    assert author.request(valid) == list(Vale.HABITS)
    assert author.request(valid+" -ValeForms=HillTuft,MistBell") == ["MistBell", "HillTuft"]
    for bad in ("-ValeHerbs", "-unattended -RenderOffscreen",
                valid+" -ValeForms=", valid+" -ValeForms=HoneyRay,honeyray",
                valid+" -ValeForms=Unknown", valid+" -ValeForms=MistBell -ValeForms=HillTuft"):
        reject(author.request, bad)
    with patch.dict(os.environ, {"UNWRITTEN_REVIEW_YIELD": ""}):
        reject(author.boundary)
    with patch.dict(os.environ, {"UNWRITTEN_REVIEW_YIELD": __file__}):
        reject(author.boundary)
    reject(author.verify_material, audit.RECEIPT)
    for lod in (-1, 4, .5, False):
        reject(Vale.model, "SeaComb", lod)
    reject(Vale.model, "OldMesh", 0)
    for change in ("finite", "index", "area", "root", "mask", "duplicate", "pigment"):
        m = Vale.model("LowTuft", 3)
        if change == "finite":
            m.points[1] = (float("nan"), 0., 0.)
        elif change == "index":
            m.faces[0] = (0, 1, len(m.points))
        elif change == "area":
            a, b, _ = m.faces[0]
            m.points[b] = m.points[a]
        elif change == "root":
            m.colors[m.buried[0]] = (.3, .2, .2, .6)
        elif change == "mask":
            m.uv[1] = (6.1, .1)
        elif change == "duplicate":
            m.faces.append(m.faces[-1])
        else:
            m.colors[0] = (1.1, .5, .1, .2)
        reject(audit.inspect_mesh, m)


def envelope(row):
    # Test all vertices against the analytical padded bounds. Tilt around
    # the same buried point in the scaled frame, then pitch onto the slope.
    levels = [Vale.model(row["name"], j) for j in range(4)]
    ref = list(zip(*levels[0].points))
    limits = [(min(a)-pad, max(a)+pad) for a, pad in zip(ref, row["extensionCm"])]
    samples, worst = 0, 0.
    for ratio in (audit.MIN_HEIGHT_RATIO, 1., audit.MAX_HEIGHT_RATIO):
        cap = audit.CAP[row["stemClass"]]*min(1., ratio)
        c = 1./math.sqrt(1.+cap*cap)
        s = cap*c
        for k in range(8):
            dx, dy = math.cos(math.tau*k/8), math.sin(math.tau*k/8)
            for m in levels:
                anchors = set(m.buried)
                for i, (x, y, z) in enumerate(m.points):
                    u = dx*x+dy*y
                    h = (z+8.)*ratio
                    du = (c-1.)*u+s*h
                    dh = (c-1.)*h-s*u
                    moved = (x+du*dx, y+du*dy, z+dh/ratio)
                    for q, (lo, hi) in zip(moved, limits):
                        assert lo <= q <= hi
                    r = math.hypot(*moved[:2])
                    assert r <= row["sweptRadiusCm"]
                    if i in anchors:
                        assert r <= row["rootRadiusCm"] and moved[2] <= -row["buriedCm"]
                    v = abs(moved[2])*ratio
                    angle = min(math.atan(audit.MAX_GRADE), math.atan2(v, r))
                    assert r*math.cos(angle)+v*math.sin(angle) <= row["tiltedRadiusCm"]
                    worst = max(worst, audit.MAX_SCALE*math.hypot(du, dh))
                    samples += 1
    assert worst < 36.
    return samples, worst


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    controls()
    data = json.loads(audit.RECEIPT.read_text(encoding="utf-8"))
    tests = [envelope(row) for row in data["forms"]]
    print("PASS vertices under tilt", sum(n for n, _ in tests),
          "maximum sampled motion cm", round(max(v for _, v in tests), 4))
