import sys
import unittest
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parent))
from TestCapePair import run
import Raster


def fixture(scaled):
    text=run(True).replace("1280,720","2560,1600")
    if scaled:
        text=text.replace("primary=0,0,2560,1600","primary=0,0,1507,942")
    return text


class RasterTest(unittest.TestCase):
    def test_single_trial_does_not_assume_reversal(self):
        text=fixture(False).replace("f=1 ","f=1091 ").replace("f=2 ","f=1092 ")
        def summary(vx):
            return Raster.route(text.replace("vx=0",f"vx={vx}"),range(1091,1093))[0]
        stop=summary(0)["phases"]["transition"]
        reverse=summary(-760)["phases"]["transition"]
        self.assertEqual(stop["along_cm_s"],(0.,0.))
        self.assertEqual(reverse["along_cm_s"],(-760.,-760.))
        self.assertEqual(stop["residual_output_px"]["n"],3)

    def test_desktop_areas(self):
        for dimensions,expected in [((1280,720),(1280,720)),((2048,1280),(1379,862)),
                                    ((2560,1600),(1507,942)),((3840,2160),(1920,1080)),
                                    ((7680,4320),(2560,1440))]:
            self.assertEqual(Raster.predict(*dimensions),expected)
        with self.assertRaises(ValueError):
            Raster.predict(1280,0)

    def test_compare_output_units(self):
        a,b=fixture(True),fixture(False)
        result=Raster.compare(a,b,range(1,3))
        self.assertAlmostEqual(result["scaled"]["input_area_ratio"],.34658056640625)
        self.assertEqual(result["native"]["usage"]["vector"],3)
        self.assertAlmostEqual(Raster.error((3,4),(0,0),(2,2)),10)
        self.assertAlmostEqual(Raster.error((1,1),(0,0),(3,4)),5)

    def test_disallow_unknown_or_conflated_results(self):
        a,b=fixture(True),fixture(False)
        for old,new in (("1507,942","1508,942"),("blur=.12","blur=.1"),("cut=0","cut=1"),
                        ("target=2560,1600","target=1280,720"),("dynamic=1","dynamic=3"),
                        ("RAD_POINT","LOST_POINT"),("uvRequest=1","uvRequest=0")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                Raster.compare(a.replace(old,new),b,range(1,3))
        for control,candidate in ((a,a),(b,a),(b,b)):
            with self.assertRaises(ValueError):
                Raster.compare(control,candidate,range(1,3))
