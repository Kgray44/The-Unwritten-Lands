import math
from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import ForestColumn as c


def records():
    return """UPLANDS digest=845b1ddb complete=1
RAD_SKY f=1321 skies=1 sky=1 fog=1 effects=3 shadows=3 post=3 vsm=1
RAD_VIEW f=1321 key=3 cut=0 hdr=0 hdrTarget=0 primary=0,0,1280,720 output=0,0,1600,900 target=1600,900 secondary=1600,900 fov=83 aa=4 evBias=-0.5 format=2 gamut=0 blur=0 overscan=1 exposure=0.7
RAD_SUN f=1321 id=10 index=0 pitch=-9 yaw=157 intensity=8 disk=.535 volumetric=1 cast=1 dynamic=1 extentKm=18 resolution=.65 scatter=1.3 strength=.609 temperature=1 kelvin=4483
RAD_SUN f=1321 id=18 index=1
RAD_FOG f=1321 id=20 enabled=1 density=.009 falloff=.2464 startCm=1200 volumeStartCm=0 distanceCm=6000 phase=.38 extinction=1
RAD_AIR_COLUMN f=1321 id=20 originZcm=0 density2=0 falloff2=.2 offset2Cm=0 fadeCm=0
RAD_CLOUD f=1321 baseKm=3 heightKm=3.4 cover=-.2 density=.008 hasCover=1 hasDensity=1 windward=1
RAD_FIELD f=1321 fogs=1 clouds=1 fogShow=1 volumeShow=1 volume=1 grid=8 slices=128 shadow=1 temporal=1 jitter=1 cap=2048
RAD_LENS f=1321 eye=0,0,874.8 aim=9,-23 local=0 highlight=.72
RAD_METER f=1321 key=3 method=0 low=0 high=16 up=3 down=2 localShadow=.8
RAD_LAYER f=1321 material=cloud
RAD_STOP pending=0
LogExit: Exiting""".splitlines()


class Column(unittest.TestCase):
    def test_budget_and_transition(self):
        for density in (.004,.009,.012,.0192,.031,.034,.05):
            for el in (-4,1,3.5,6.5,9,17,24,39,46,61):
                for rain in (0.,.17,.5,.75,1.):
                    low,high=[c.response(el,density,rain=rain,quality=x) for x in (.55,1.)]
                    self.assertTrue(all(i<=j for i,j in zip(low,high)))
                    self.assertLessEqual(high[0]*density,max(.034,density)+1e-9)
                    self.assertGreaterEqual(high[0],1.)
                    if rain>=.75 or el<=1 or el>=46:
                        self.assertEqual(high,c.response(el,density,quality=0.,rain=rain))
        self.assertEqual(c.response(9,.009,day=0.),(1.,.2,1.))
        self.assertEqual(c.response(9,.009,second=.012)[0],1.)
        self.assertEqual(c.response(9,.009,base=0.)[0],0.)

    def test_independent_height_layers(self):
        for z,pitch in ((0.,0.),(874.8,9.),(4534.85,-17.)):
            tau=c.medium(z,.009,.2464,pitch)
            brute=sum(.0005*.009*2**(-.0002464*(z+(i+.5)*math.sin(math.radians(pitch)))) for i in range(3000))
            self.assertAlmostEqual(tau,brute,places=9)
        self.assertAlmostEqual(c.envelope(c.medium(874.8,.009,.2464,0),c.response(9,.009),15)[0],.95703,places=5)

    def test_log_and_rejections(self):
        def read(rows):
            return c.capture(rows,1321,1321)
        a=read(records())
        self.assertEqual(c.model(a[1321])["angle"],0.)
        self.assertTrue(c.model(a[1321])["configured"])
        b=read([x.replace("enabled=1","enabled=0") for x in records()])
        self.assertIsNone(list(c.compare(a,b))[0][3]["unshadowed"])
        for old,new in (("key=3 method","key=4 method"),("pending=0","pending=1"),
                        ("id=20 enabled","id=11 enabled"),("aim=9","aim=10"),
                        ("1280","1100"),("grid=8","grid=16"),("cover=-.2","cover=.2"),
                        ("845b1ddb","deadbeef"),("cut=0","cut=1"),("hdrTarget=0","hdrTarget=1")):
            with self.assertRaises(ValueError,msg=old):
                list(c.compare(a,read([x.replace(old,new) for x in records()])))
        with self.assertRaises(ValueError):
            read(records()+records()[2:3])


if __name__=="__main__":
    unittest.main()
