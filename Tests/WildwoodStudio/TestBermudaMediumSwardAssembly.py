import math
import unittest
import BermudaMediumSwardAssembly as M


class TestMediumSward(unittest.TestCase):
    def test_deterministic_irregular_root_keys(self):
        a = M.make_candidates(318505603)
        b = M.make_candidates(318505603)
        c = M.make_candidates(0x5ad3341)
        self.assertEqual(a,b)
        self.assertNotEqual(a,c)
        self.assertGreater(len(a),1000)
        self.assertEqual(len({(x,y) for _,_,x,y in a}),len(a))
        for _,key,x,y in a:
            self.assertGreater(key,0)
            self.assertLess(abs(x*M.STEP),M.WIDTH_M/2)
            self.assertLess(abs(y*M.STEP),M.HEIGHT_M/2)
            self.assertGreater(M.field(x*M.STEP,y*M.STEP,318505603),0.)
        self.assertLess(M.field(.54,.39,318505603),0.)
        self.assertGreater(M.field(0.,0.,318505603),.2)
    def test_true_bottom_spacing_not_nominal_only(self):
        root=M.PhysicalRoots();root.add([(0.,0.),(.004,0.)])
        self.assertTrue(root.clears([(.018,0.),(.014,0.)]))
        self.assertFalse(root.clears([(.018,0.),(.010,0.)]))
        self.assertFalse(root.clears([(-.003,0.)]))
        self.assertTrue(root.clears([(-.012,0.)]))
        self.assertEqual(M.ROOT_ORDINAL_DENOMINATOR,4096)
    def test_bounded_real_source_contract(self):
        self.assertEqual(len(M.NAMES),4)
        self.assertEqual(M.CELL_CAP*4,M.NEAR_CAP)
        self.assertEqual(M.B.PATCH_M,.5)
        self.assertEqual(M.B.ATLAS_CLIP,.333)
        self.assertAlmostEqual(M.STEP,.0005)
        self.assertTrue(M.B.FBX_PIN and M.B.ALPHA_PIN)
        self.assertTrue(math.isfinite(M.field(0.,0.,17)))
        with self.assertRaises(ValueError):
            M.assemble(1,{}, {}, cap=M.CELL_CAP+1)

if __name__=="__main__":
    unittest.main()
