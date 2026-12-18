from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
from LightStudy import sightline


class TestAngles(unittest.TestCase):
    def test_geometry(self):
        # With the sun at 10 degrees above the rear horizon the apex lies
        # 32 degrees above the forward horizon even on a rotated island.
        for yaw in (-175.,20.,105.):
            self.assertGreater(sightline((32.,yaw,0.),2.,1.6,10.,yaw,5.),0)
            self.assertEqual(sightline((20.,yaw,0.),4.,1.6,10.,yaw,5.),0)
            self.assertEqual(sightline((0.,yaw+180.,0.),90.,1.6,10.,yaw,5.),0)

    def test_dark_and_high_sun(self):
        for sun,light in [(-8.,1.),(10.,0.),(43.,8.)]:
            self.assertEqual(sightline((30.,160.,0.),90.,1.6,sun,160.,light),0)
        with self.assertRaises(ValueError):
            sightline((0.,float("nan"),0.),90.,1.6,10.,160.,5.)
