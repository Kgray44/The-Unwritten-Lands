"""Reproduce the windfall rear-foot ray miss on the authored meshes.

The ideal plane here isolates the trace interval. Footing.mjs checks the
actual installed terrain and collision from the Unreal route.
"""
from pathlib import Path
import math
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Arbor"))
from Windfall import model

PADS = {
    "OverturnRib": [(-20,60,10), (-20,138,10), (53,60,10), (53,138,10),
                    (87,99,19), (8,-56,18), (10,0,22)],
    "UndercutRib": [(6,-39,10), (6,39,10), (79,-39,10), (79,39,10), (113,0,19)]
}


def edges(mesh, pad):
    x,y,r = pad
    for face in mesh.faces:
        heights = [z for a,b,z in (mesh.points[i] for i in face) if math.hypot(a-x,b-y) < r]
        if heights and min(heights) <= -4 and max(heights) >= 2:
            yield min(heights), max(heights)


def verify():
    count = 0
    for form, pads in PADS.items():
        for tier in range(4):
            mesh = model(form,tier)
            for index, pad in enumerate(pads):
                candidates = list(edges(mesh,pad))
                assert candidates
                if index == 4:
                    assert min(top for _,top in candidates) > 31.
                for nz in [1., .99, .95, .91]:
                    # The signed orthogonal offset is local Z. At fixed
                    # world XY the vertical offset is Z divided by normal Z.
                    original = any(-25 < lo/nz < hi/nz < 25 for lo,hi in candidates)
                    assert original == (index != 4)
                    for bed in [-1.,0.,1.]:
                        assert any(lo/nz < bed < hi/nz and abs(bed) < 25 for lo,hi in candidates)
                        count += 1
    print("PASS", count, "ideal floor cases across 48 pads and tiers")


if __name__ == "__main__":
    verify()
