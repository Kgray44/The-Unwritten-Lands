import math
import sys
import unittest
from unittest.mock import patch

with patch.dict(sys.modules, {"unreal": object()}):
    from Fir import _fir


class TestFirRange(unittest.TestCase):
    def test_horizon(self):
        for level, budget in enumerate((21108, 6202, 2738, 440)):
            mesh = _fir(level)
            self.assertEqual(len(mesh.faces), budget)
        self.assertEqual(vars(mesh), vars(_fir(3)))
        for face in mesh.faces:
            self.assertEqual(len(set(face)), 3)
            self.assertTrue(all(0 <= i < len(mesh.points) for i in face))
        for p, n, c in zip(mesh.points, mesh.normals, mesh.colors, strict=True):
            self.assertAlmostEqual(math.hypot(*n), 1.)
            self.assertTrue(0 <= c[3] <= 1.)
            self.assertTrue(all(math.isfinite(x) for x in p))
        near = _fir(2)
        for axis in range(3):
            for extreme in (min, max):
                def extent(m):
                    return extreme(p[axis] for p in m.points)
                self.assertLess(abs(extent(near) - extent(mesh)), 30.)
