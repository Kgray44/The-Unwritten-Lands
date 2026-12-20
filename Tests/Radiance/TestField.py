import sys
from pathlib import Path
import unittest

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import ForestLight as light
import SpruceMotion as spruce


class ForestLight(unittest.TestCase):
    def test_hold(self):
        rows = ["WILDWOOD_CANOPY parents=1608 snapshot=f369b846551a948a bytes=257480",
                "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Mulch",
                "WILDWOOD_LITTER bound=1 frames=190",
                "WOODLAND_LIGHT elevation=61.0 kelvin=6500 sun=9.0 cover=-0.35 air=1.000 rain=0.000",
                "REGION_EYE digest=845b1ddb detached=" + light.HOLDS[19][0],
                *[f'Tracing Screenshot "ScreenShot000{n}" taken with size: 1280 x 720' for n in (19,20)]]
        log = "\n".join(rows)
        light.verify(log,"Noon",19)
        for wrong in (log.replace("1608","8922"), log.replace("83.000","90.000"),
                      log.replace("rain=0","rain=1"), log.replace("720","800"),
                      log+"\n"+rows[-1], "\n".join(rows[:-1]+[rows[4],rows[-1]])):
            with self.assertRaises(ValueError):
                light.verify(wrong,"Noon",19)

    def test_peak_is_a_site_union(self):
        a = np.array([[[255,255,255],[0,0,0],[250,40,60]]],dtype=np.uint8)
        b = np.array([[[255,255,255],[0,255,0],[249,60,10]]],dtype=np.uint8)
        self.assertEqual(light.codes(a,b)[:4], (3,2,1,3))
        with self.assertRaises(ValueError):
            light.codes(a,a.astype(float))


class SpruceMotion(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.plant = spruce.spire()

    def test_reset_and_coalescing(self):
        last, prior, valid = spruce.previous_indices([7,7,8,8,9,9,10,12],
            [False,False,False,False,True,False,False,False])
        self.assertEqual(last.tolist(), [1,3,5,6,7])
        self.assertEqual(prior.tolist(), [1,1,5,5,7])
        self.assertEqual(valid.tolist(), [False,True,False,True,False])
        with self.assertRaises(ValueError):
            spruce.previous_indices([3,2],[False,False])

    def test_clock_and_wind(self):
        for hz in (24,60):
            for case in ("steady","rise","gust","resync"):
                live, previous, motion = spruce.replay(self.plant,hz,case)
                self.assertGreater(motion.max(),0.)
                np.testing.assert_allclose(previous,0.,atol=1e-10)
                if case=="steady":
                    np.testing.assert_allclose(live,0.,atol=1e-10)
                elif case=="resync":
                    self.assertEqual(np.count_nonzero(live.max(axis=1)>0.),1)
                    self.assertGreater(live.max(),.35)
                else:
                    self.assertTrue(.001 < live.max() < .035)

    def test_controls(self):
        clock, mid = spruce.scenario(24,"rise")
        positions = spruce.displacement(self.plant,clock,mid)
        np.testing.assert_array_less(abs(positions), np.broadcast_to([34.001,34.001,7.001],positions.shape))
        np.testing.assert_allclose(spruce.displacement(self.plant,clock,mid,distance=13500.),0.)
        calm = spruce.Inputs(0*mid.wind,mid.gust,mid.epoch,mid.response)
        np.testing.assert_allclose(spruce.displacement(self.plant,clock,calm),0.)
        np.testing.assert_allclose(spruce.pixels(self.plant,positions,2560),2*spruce.pixels(self.plant,positions))


if __name__ == "__main__":
    unittest.main()
