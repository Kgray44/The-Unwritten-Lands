import random
import unittest
from GroundVibrancy import OLD,LIVING,apply_living,hold

class LivingGroundTests(unittest.TestCase):
    def setUp(self):
        self.head='float vkWoods,vkDamp,green,vlSite,field,veTalus,humus,vkOpen;\n'
        self.tail='float reservoir = saturate(GroundWetness);\nreturn saturate(base * GroundTint.rgb * shade);'
    def test_exact_one_composition_and_inherited_tail(self):
        v2=self.head+OLD+self.tail
        result=apply_living(v2)
        self.assertEqual(result.replace(LIVING,OLD),v2)
        self.assertIn('base=lerp(base,lhBase,lhScan)',result)
        self.assertIn('rough=lerp(rough,clamp(lhPack.g,.24,.96),lhScan)',result)
        self.assertIn('SurfaceAO=lerp(SurfaceAO,lhPack.r,lhScan)',result)
        self.assertIn('lhScan*lhFine',result)
        self.assertTrue(result.endswith(self.tail))
    def test_reject_missing_changed_or_duplicate_composition(self):
        for source in (self.head+self.tail,self.head+OLD+OLD+self.tail,
                       self.head.replace('vlSite','unknown')+OLD+self.tail,
                       self.head+OLD.replace('lhDry','other')+self.tail):
            with self.assertRaises(ValueError):apply_living(source)
    def test_woodland_moist_organic_and_raised_mineral(self):
        dry=(.1,.2,.1,.1,-.2,.6,.2,.1,.8,-.2,.4,.07)
        organic=(.9,.8,.7,.7,.2,.1,.7,.8,.1,.2,.3,.03)
        mineral=organic[:-2]+(.9,.2)
        self.assertLess(hold(*dry),.10)
        self.assertGreater(hold(*organic),.50)
        self.assertLess(hold(*mineral),.13)
        self.assertEqual(hold(*organic,ecology=0),0)
    def test_bounded_scan_coverage_and_zero_control(self):
        rng=random.Random(456)
        for _ in range(2500):
            v=tuple(rng.random() for _ in range(12))
            self.assertGreaterEqual(1-hold(*v),.42)
            self.assertLessEqual(1-hold(*v),1.)
            self.assertEqual(hold(*v,ecology=0),0.)

if __name__=='__main__':unittest.main()
