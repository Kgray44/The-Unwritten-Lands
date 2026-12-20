from pathlib import Path
import math
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CloudTravel as cloud


class Cloud(unittest.TestCase):
    def test_link_required(self):
        row = "GENESIS_CLOUD linked key=Layout_WindControls initial=(R=1.000000,G=1.000000,B=0.500000,A=0.333333)"
        self.assertEqual(cloud.link(row)[1],(1.,1.,.5,.333333))
        for bad in ("",row+"\n"+row,row.replace("R=1.000000","R=nan"),
                    row.replace("1.000000","0.000000"),row.replace("Layout_WindControls","Fog")):
            with self.assertRaises(ValueError):
                cloud.link(bad)

    def test_quadrature(self):
        for span in (3.,7.,8.,120.):
            for t in (0.,.2,span*.5,span,span+1.,3600.):
                u = min(t/span,1.)
                expected = span*u**3*(1.-u*.5)+max(0.,t-span)
                self.assertAlmostEqual(cloud.exposure(t,span),expected)

    def test_controls_and_restore(self):
        result,edits = cloud.cases(math.sqrt(2.))
        expected = dict(drift=60.,base=600.*.5/math.sqrt(40.),
                        bearing=1200.*math.sin(math.radians(2.5)),stop=600.,
                        multiplier_after_rise=296.5*.6*.1,rise_after_rise=.33,
                        profile_rise=0.,profile_drift=72.)
        for name,seconds in expected.items():
            self.assertAlmostEqual(result[name]["old_jump"],seconds,delta=.0002)
        self.assertGreater(result["rise_mid"]["old_jump"],.08)
        for row in [*result.values(),*edits]:
            self.assertEqual(row["new_jump"],0.)
            self.assertLess(row["oracle_error"],1.e-10)
            self.assertLess(row["float_error"],.0001)

    def test_multiple_clocks_and_long_holds(self):
        for gain in (.7,1.,math.sqrt(2.)):
            events = [(2.,12+4j,0j),(3.,0j,18+6j),(4.,24+8j,24+8j)]
            for row in cloud.independent(events,gain):
                self.assertEqual(row["new_jump"],0.)
                self.assertAlmostEqual(row["oracle_error"],0.)
            for age in (600,3600,14400):
                for hz in (24,60):
                    self.assertLess(cloud.precision(gain,hz,age),.005)
        with self.assertRaises(ValueError):
            cloud.independent(events[::-1],1.)
        for bad in ((0.,0j,0j),(2.,math.nan,0j)):
            with self.assertRaises(ValueError):
                cloud.independent([bad],1.)


if __name__=="__main__":
    unittest.main()
