import unittest
from OpacityGeometry import Mask,area

T=[(0.,0.,0.,0.,0.),(1.,0.,1.,0.,0.),(0.,1.,0.,1.,0.)]

class OpacityGeometryTest(unittest.TestCase):
    def test_solid_preserves_exact_triangle(self):
        self.assertEqual(Mask([255]*16,4,.5).pieces(T),[tuple(T)])
    def test_clear(self):
        self.assertEqual(Mask([0]*16,4,.5).pieces(T),[])
    def test_boundary_hole_and_world_interpolation(self):
        mask=Mask([255,0,255,0],2,.5)
        result=mask.pieces(T)
        self.assertAlmostEqual(sum(map(area,result)),.375)
        for tri in result:
            for u,v,x,y,z in tri:
                self.assertAlmostEqual(u,x); self.assertAlmostEqual(v,y); self.assertEqual(z,0)
    def test_degenerate_and_budget_rejected(self):
        with self.assertRaises(ValueError):
            Mask([255]*4,2,.5).pieces([T[0],T[0],T[2]])
        with self.assertRaises(ValueError):
            Mask([255,0,0,255],2,.5).pieces(T,budget=1)

if __name__=="__main__": unittest.main()
