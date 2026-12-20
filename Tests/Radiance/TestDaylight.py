from pathlib import Path
import sys
import unittest
import math
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import Daylight as d


class Lighting(unittest.TestCase):
    def test_openings_keep_real_occlusion(self):
        for name,c in d.HOLDS:
            t,k=d.integrate(**c,openings=d.GAPS)
            for trial in (False,True):
                z,black=d.integrate(**c,openings=(),trial=trial)
                v,lit=d.integrate(**c,openings=d.GAPS,trial=trial)
                _,open_sky=d.integrate(**c,openings=((0.,1.),),trial=trial)
                self.assertEqual(t,z)
                self.assertEqual(z,v)
                self.assertEqual(black,0.)
                self.assertTrue(0<lit<open_sky)
                if trial and name in ("morning","late wood","clearing"):
                    self.assertGreater(lit,k*1.35)

    def test_no_new_light_in_flat_conditions(self):
        self.assertEqual(d.gain(61,True,0,0),1)
        self.assertEqual(d.gain(9,True,1,1),1)
        self.assertEqual(d.gain(9,True,0,1,day=0),1)
        self.assertAlmostEqual(d.gain(9,True,0,1),1.46)
        for g in (.2,.38):
            s=sum(d.hg(g,math.degrees(math.acos((i+.5)/500-1))) for i in range(1000))
            self.assertAlmostEqual(s*4*math.pi/1000,1.,places=5)

    def test_moon_and_downpour_restore_authored_phase(self):
        for original in (-.34,0.,.11,.2,.39,.6):
            for rain in (0.,.12,.43,.8,1.):
                series=[d.phase(original,i/200.,rain) for i in range(201)]
                self.assertEqual(series[0],original)
                self.assertEqual(series,sorted(series))
                if rain>=.8 or original<0. or original>=.38:
                    self.assertEqual(min(series),max(series))
                if rain<=.12 and 0.<=original<.38:
                    self.assertEqual(series[-1],.38)
                self.assertLess(max(abs(b-a) for a,b in zip(series,series[1:])),.004)
        for a in (7.,21.,45.,110.,171.):
            for sun,rain in ((0.,0.),(.01,.1),(1.,1.)):
                self.assertEqual(d.hg(.2,a),d.hg(d.phase(.2,sun,rain),a))

    def test_shadow_preserves_open_and_disabled(self):
        for strength in (0.,.2,.42,.68,1.):
            self.assertEqual(d.cloud(strength,0.,True),1.)
            for depth in (.25,1.,3.,9.):
                a=d.cloud(strength,depth)
                b=d.cloud(strength,depth,True)
                self.assertTrue(0.<b<=a)
                if strength==0. or strength>=.68:
                    self.assertEqual(a,b)


if __name__=="__main__":
    unittest.main()
