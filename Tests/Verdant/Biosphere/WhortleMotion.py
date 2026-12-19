"""Independent extreme class-1 rotation and cost checks, with no editor."""
import json
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere"))
import WhortleFull as full
import Lowbush as old
import ValeAudit as audit


def check():
    spec = json.loads(full.RECEIPT.read_text(encoding="utf-8"))
    assert spec == full.measure()
    row, = spec["forms"]
    assert row["stemClass"] == 1 and row["asset"] != old.path("Whortle")
    assert row["triangles"] == [6594,4194,1285,600]
    low = old.measure()["forms"][0]
    assert [x-y for x,y in zip(row["triangles"],low["triangles"])] == [2820,1920,585,180]
    assert full.selection("-WhortleFull -unattended -RenderOffscreen") == ["WhortleFull"]
    for line in ("", "-WhortleFull", "-Lowbush -unattended -RenderOffscreen",
                 "-WhortleFull -unattended -RenderOffscreen -WhortleFullForms=Whortle"):
        try:
            full.selection(line)
        except ValueError:
            continue
        raise AssertionError(line)

    # HerbWind.py rotates the whole instance about local -8 cm, after
    # nonuniform scale, with combined foot and wind lean capped at .15.
    # The catalogue already bounds arbitrary angle analytically. Independently
    # sweep bearings and extreme aspect ratios on the float32 vertex stream.
    models = [full.model("WhortleFull", i) for i in range(4)]
    lod0 = np.asarray(models[0].points)
    pad = np.asarray(row["extensionCm"])
    ceiling, base = lod0.max(axis=0)+pad, lod0.min(axis=0)-pad
    peak, reach, samples = 0., 0., 0
    for i, mesh in enumerate(models):
        source = old.model("Whortle", i)
        assert mesh.buried == source.buried and mesh.anchors[:len(source.anchors)] == source.anchors
        assert mesh.points[:len(source.points)] == source.points
        assert mesh.faces[:len(source.faces)] == source.faces
        p = np.asarray(mesh.points, dtype=np.float32).astype(np.float64)
        pivot = np.array(spec["pivotCm"])
        for ratio in (.84, 1., 1.19):
            scale = np.array([1.,1.,ratio])*audit.MAX_SCALE
            arm = (p-pivot)*scale
            theta = np.arctan(.15*min(1.,ratio))
            for angle in np.arange(32)*np.pi/16.:
                axis = np.array([-np.sin(angle),np.cos(angle),0.])
                first = np.cross(axis,arm)
                delta = first*np.sin(theta)+np.cross(axis,first)*(1.-np.cos(theta))
                local = p+delta/scale
                assert np.all(local>=base) and np.all(local<=ceiling)
                assert np.max(local[mesh.buried,2]) < -7.6
                moved = local*scale
                radius = np.linalg.norm(moved[:,:2],axis=1)
                tilt = np.minimum(np.arctan(.61),np.arctan2(abs(moved[:,2]),radius))
                reach = max(reach,(radius*np.cos(tilt)+abs(moved[:,2])*np.sin(tilt)).max())
                peak = max(peak,np.linalg.norm(delta,axis=1).max())
                samples += len(p)
    assert reach<=30.*audit.MAX_SCALE<44. and peak<36.
    print("PASS WhortleFull samples",samples,"peak cm %.4f reach cm %.4f" % (peak,reach))


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("enable assertions")
    check()
