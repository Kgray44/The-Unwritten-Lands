"""Run the mesh recipe without the editor. Native build checks are separate."""
import math
import sys
import unittest
from unittest.mock import patch

with patch.dict(sys.modules, {"unreal": object()}):
    from Marram import _patch


class TestMarram(unittest.TestCase):
    def test_grass_fit_envelope(self):
        # Placement strips the rendering-only wind padding. A wider distant
        # crown must never leave the base mesh's undeformed footprint.
        points = _patch(0).points
        bounds = [(min(axis), max(axis)) for axis in zip(*points)]
        for level in (1, 2):
            for point in _patch(level).points:
                for x, (lo, hi) in zip(point, bounds, strict=True):
                    self.assertTrue(lo <= x <= hi, (level, point, lo, hi))

    def test_lods(self):
        previous = None
        for level, budget in enumerate([1140,342,57]):
            mesh = _patch(level)
            self.assertEqual(len(mesh.faces),budget)
            self.assertEqual(mesh.points,_patch(level).points)
            tips = set()
            for p, n, c, uv in zip(mesh.points,mesh.normals,mesh.colors,mesh.uv,strict=True):
                self.assertAlmostEqual(math.hypot(*n),1.)
                self.assertTrue(all(0 <= v <= 1 for v in c))
                if uv[1]==0:
                    self.assertEqual(c[3],0)
                    self.assertEqual(p[2],-6)
                if uv[1]==1:
                    tips.add((p,c))
            if previous:
                self.assertTrue(tips < previous)
            previous = tips
            for a,b,c in mesh.faces:
                p,q,r = (mesh.points[i] for i in (a,b,c))
                x,y,z = (j-i for i,j in zip(p,q))
                u,v,w = (j-i for i,j in zip(p,r))
                self.assertGreater(math.hypot(y*w-z*v,z*u-x*w,x*v-y*u),.001)


if __name__=="__main__":
    unittest.main()
