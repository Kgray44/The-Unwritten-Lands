import contextlib
import io
import math
import unittest

from SurveyNeedles import bound, ranges


class NeedleRange(unittest.TestCase):
    def test_zephyr(self):
        # Step the air state at mixed gust and rain. Check the displacement
        # inequalities after each step independent of the sampled endpoint.
        for hz in (24,60,120):
            for sign in (-1,1):
                for phase in (0.,1.,2.,3.):
                    wind=(6.*sign,2.)
                    start=(0.,0.,5.)
                    position=list(start)
                    velocity=[0.]*3
                    blend=1.-math.exp(-6./hz)
                    for k in range(1,2*hz+1):
                        t=k/hz
                        gust=.5+.5*math.sin(4.*t+phase)
                        rain=k%5*.25
                        carry=.14*(.58+.81*gust)
                        swing=.087*math.sin(phase+6.*t)
                        a,b=wind
                        target=(a*carry-b*swing,b*carry+a*swing,-1.98*(1.+.3*rain))
                        for j in range(3):
                            velocity[j]+=(target[j]-velocity[j])*blend
                            position[j]+=velocity[j]/hz
                        x,y,m,n=bound(start,position,wind)
                        self.assertTrue(0<=x<=m and y<=n)

    def test_signed_range(self):
        text = ('PROVINCE_NEEDLE seed=232 reach=0 fall=0 heads=126 id=101\n'
                'PROVINCE_NEEDLE seed=204 reach=0 fall=0 heads=144 id=102\n'
                'PROVINCE_NEEDLE seed=17437 reach=1 fall=0 heads=162 id=103\n'
                'PROVINCE_TIP_RANGE seed=232 id=101 reach=0 wind=6,0 heads=126 tested=252 possible=0 '
                'local=-1 patch=-1 face=-1 tip_cm=0,0,0 wet_cm=0,0,0\n'
                'PROVINCE_TIP_RANGE seed=204 id=102 reach=0 wind=6,0 heads=144 tested=288 possible=8 '
                'local=77 patch=9 face=7 tip_cm=0,0,300 wet_cm=105,21,0\n')
        with contextlib.redirect_stdout(io.StringIO()):
            ranges(text)
            for source,changed in [('wind=6,0','wind=-6,0'),('tested=288','tested=283'),
                    ('tested=252','tested=0'),('local=77','local=1'),('possible=8','possible=0'),
                    ('patch=-1','patch=2'),('105,21','305,21'),('105,21','105,101'),
                    ('reach=1 fall','reach=0 fall'),('id=101 reach','id=999 reach')]:
                with self.assertRaises(AssertionError):
                    ranges(text.replace(source,changed))


if __name__=='__main__':
    unittest.main()
