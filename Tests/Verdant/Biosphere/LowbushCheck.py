"""Independent authoring checks. No Unreal import, asset writes or activation."""
import json
from math import atan2, hypot, pi
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere"))
import Lowbush as pair
import ValeAudit

if not __debug__:
    raise RuntimeError("enable assertions")


def anchor_gap(p, ring):
    # Closed clockwise rim. Test the winding and the closest segment.
    minimum = 100.
    angle = 0.
    for u, v in zip(ring, ring[1:]):
        a, b = u[0]-p[0], u[1]-p[1]
        c, d = v[0]-p[0], v[1]-p[1]
        angle += atan2(a*d-b*c, a*c+b*d)
        x, y = c-a, d-b
        t = min(1., max(0., -(a*x+b*y)/(x*x+y*y)))
        minimum = min(minimum, hypot(a+t*x, b+t*y))
    assert abs(angle+2.*pi)<1.e-6
    return minimum


record = json.loads(pair.RECEIPT.read_text(encoding="utf-8"))
assert pair.measure() == record
for row in reversed(record["forms"]):
    for tier in (3, 0, 2, 1):
        mesh = pair.model(row["name"], tier)
        assert ValeAudit.inspect_mesh(mesh) == row["sha256"][tier]
        if row["stemClass"] == 0:
            assert all(v[3] == 0. for v in mesh.colors)
            if tier<2:
                mid = mesh.buried[0]
                ring = mesh.points[mid-len(mesh.buried):mid]
                gaps = [anchor_gap(p, ring) for i, (_, p, _) in enumerate(mesh.anchors)
                        if tier == 0 or i%2 != 0]
                assert min(gaps)>.5 and len(gaps)==(196, 98)[tier]
                print(tier, len(gaps), "fronds, minimum boundary margin cm", round(min(gaps), 4))
            assert row["tiltedRadiusCm"]<=22
        else:
            assert len([a for a in mesh.anchors if a[0]=="pedicel"])==7
            assert row["tiltedRadiusCm"]<=30
        assert row["supportCm"]<=30 and row["buriedCm"]>=5.6
        assert row["tiltedRadiusCm"]*.01*ValeAudit.MAX_SCALE<.44

flags = "-unattended -RenderOffscreen -Lowbush"
assert pair.selection(flags) == ["Whortle", "FeatherMat"]
assert pair.selection(flags+" -LowbushForms=FeatherMat") == ["FeatherMat"]
for invalid in ("", "-Lowbush", flags+" -LowbushForms=Other", flags+" -LowbushForms=Whortle,Whortle"):
    try:
        pair.selection(invalid)
    except ValueError:
        continue
    raise AssertionError(invalid)
print("PASS two independent growth forms, eight levels and guarded selection")
