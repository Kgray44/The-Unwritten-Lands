from pathlib import Path
import sys, unittest
W=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(W/'Tools/Verdant/Studio'))
from StudioDuffHabitatOpticsMaterial import *
class Test(unittest.TestCase):
    def test_exact_change(self):
        self.assertEqual(HLSL.replace(NEW_WET,OLD_WET,1),BASE)
        self.assertEqual(TILE_METRES['Rock'],3)
        self.assertEqual(PARAMS['GroundWetness'],0)
    def test_actual_anchor_dry(self):
        for m,e in ((.993,.028),(.923,.123),(.181,.576)):
            factors,rough=response(m,e,0,(.2,.3,.2,.2,.1),.8)
            self.assertAlmostEqual(factors[0],1-.22*m*(1-.65*e))
            self.assertEqual(factors[1:],(1,1,1,1))
            self.assertAlmostEqual(rough,.8)
    def test_actual_owner_response(self):
        for film in (0,.4,1):
            f,r=response(.993,.028,film,(.2,.3,.2,.2,.1),.8)
            self.assertAlmostEqual(f[0],1-.22*max(.993*(1-.65*.028),film))
            self.assertAlmostEqual(f[1],1-.22*film)
            self.assertAlmostEqual(f[4],1-.077*film)
            self.assertAlmostEqual(r,.8-.16*film*.95)
        self.assertEqual(response(.93,.1,1,(1,0,0,0,0),.8,0),((1,1,1,1,1),.8))
        with self.assertRaises(ValueError):response(.2,.2,0,(1,1,1,1,1),.8)
    def test_author_contract(self):
        p=(W/'Tools/Verdant/Studio/AuthorStudioDuffHabitatOptics.py').read_text()
        compile(p,"author","exec")
        self.assertIn('actual_all_texture_objects_unchanged=15',p)
        self.assertIn('sha(parent_receipt)==parent_sha',p)
        self.assertIn('assert row==old',p)
        self.assertIn('live_owner_runtime_verified=False',p)
        self.assertNotIn('set_editor_property("texture",tex)',p)
        self.assertIn('tags.get("Dimensions","")',p)
        self.assertNotIn('assert tex.blueprint_get_size_x()',p)
if __name__=="__main__":unittest.main()
