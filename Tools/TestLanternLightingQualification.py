"""Synthetic evidence parser/image checks; no actual native launch."""
import tempfile
import unittest
from pathlib import Path
from PIL import Image
import LanternLightingQualification as Q

class LightingTest(unittest.TestCase):
    def test_routes_and_private_config(self):
        a,end=Q.route(False);b,again=Q.route(True)
        self.assertEqual(end,again)
        self.assertEqual(a.replace("LanternControl","LanternTwin"),b)
        self.assertEqual(a.count(":Shot"),7)
        self.assertIn("Hardware=1",Q.config(1,23));self.assertIn("Shelter=23",Q.config(1,23))
        self.assertIn("Hardware=0",Q.config(0,0));self.assertIn("Sun=0",Q.config(1,23))
        # UE5.9 wipes custom user config on missing serialized Version.
        self.assertIn("[/Script/Engine.GameUserSettings]\nVersion=5\n",Q.config(1,23))
        self.assertIn("LastUserConfirmedResolutionSizeX=1600",Q.config(1,23))
    def test_camera_and_ground_location_match(self):
        site={x:("1,2,3","0,0","83") for x in Q.SITES}
        self.assertTrue(Q.same_sites(site,site))
        bad=dict(site);bad["Dense"]=("3,5,8","0,0","83")
        self.assertFalse(Q.same_sites(site,bad))
    def test_severe_white_gray_black_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            f=Path(d)/"test.png"
            for rgb,wanted in (((100,72,44),True),((235,235,235),False),((0,0,0),False)):
                Image.new("RGB",(1600,900),rgb).save(f)
                self.assertEqual(Q.actual_pixels_supported({"Ground":{"stats":Q.image_stats(f,"Ground")}}),wanted)
if __name__=="__main__":unittest.main()
