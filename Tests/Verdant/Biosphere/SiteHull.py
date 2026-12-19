"""Print SampleSites' offline convex fixture from the original GroveArt source."""
from collections import Counter
from itertools import combinations
from pathlib import Path
import sys
from types import ModuleType
from unittest.mock import patch

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[3]/"Tools"))
with patch.dict(sys.modules, unreal=ModuleType("unreal")):
    from GroveArt import _boulder


def fixture():
    # RockFit.py requests a single hull without simplification. Round to source
    # mesh floats and weld the seam. Enumerating supporting triangles suffices
    # here because no supporting plane contains more than three distinct points.
    raw = np.asarray(_boulder().points, dtype=np.float32)
    raw[abs(raw) < 1e-9] = 0.
    p = np.unique(raw, axis=0).astype(float)/100.
    assert len(p) == 109
    limits = (p.max(axis=0)-p.min(axis=0))/2
    assert np.allclose(limits, [1.1020941162, .8347910309, .8763725281], atol=1e-6, rtol=0.)
    edges = Counter()
    faces = []
    for i in range(len(p)-2):
        j, k = np.asarray(list(combinations(range(i+1, len(p)), 2))).T
        axes = np.cross(p[j]-p[i], p[k]-p[i])
        distances = np.einsum('ij,kj->ik', axes, p-p[i])
        for sign in (1, -1):
            for t in np.flatnonzero((sign*distances).max(axis=1) < 1e-11):
                assert np.count_nonzero(abs(distances[t]) < 1e-11) == 3
                a, b, c = (i, j[t], k[t]) if sign == 1 else (i, k[t], j[t])
                faces.append((a, b, c))
                edges.update(((a, b), (b, c), (c, a)))
    assert faces and all(n == 1 and edges[b, a] == 1 for (a, b), n in edges.items())
    assert len(set(a for a, _ in edges))-len(edges)//2+len(faces) == 2
    print("const Point Vertices[]={")
    for x, y, z in p:
        print(f"    {{{x!s},{y!s},{z!s}}},")
    print("};\nconstexpr int Faces[][3]={")
    for a, b, c in faces:
        print(f"    {{{a},{b},{c}}},")
    print("};")


if __name__ == "__main__":
    fixture()
