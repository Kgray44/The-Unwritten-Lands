import unittest
from StudioHitEvidence import MODES,profile_ini,actual_profile,inspect

class StudioHitEvidenceTest(unittest.TestCase):
    def test_private_profiles_differ_only_hardware(self):
        h=profile_ini(True);s=profile_ini(False)
        self.assertEqual(h.replace("Hardware=1","Hardware=0").replace("Lumen=1","Lumen=0"),s)
        self.assertIn("Version=5",h)
        self.assertIn("Sun=0\nFog=0",h)
    def test_actual_route_state(self):
        scenes=("Forest","Bank","Raised","Slope","Offtrail","ForestReturn")
        def rows(hardware):
            return "\n".join(f"STUDIO_COVERAGE_LIGHT scene={name} rt=1 rt_enable=1 lumen_hw={hardware} gi_method=1 vsm=1 volumetric=1 adaptation=2" for name in scenes)
        self.assertEqual(actual_profile(rows(1),True)["profile"],"hardware")
        self.assertEqual(actual_profile(rows(0),False)["profile"],"software")
        with self.assertRaises(ValueError):actual_profile(rows(0),True)
        with self.assertRaises(ValueError):actual_profile(rows(1).replace("scene=Forest","scene=Other",1),True)
    def test_mode_and_reject_missing(self):
        self.assertEqual(MODES,(0,6,14,5,12,13,0))
        with self.assertRaises(ValueError):inspect("",None)
        with self.assertRaises(ValueError):inspect("STUDIO_LUMEN_HIT_FAIL",None)
if __name__=="__main__":unittest.main()
