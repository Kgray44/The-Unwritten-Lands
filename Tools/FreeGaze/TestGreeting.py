"""Fixture-only rejection checks for the two-world log reader."""
import unittest
from GreetingReport import inspect


def example():
    text=["LogInit: Command Line: -FreeGaze -GazePair -GazeGreeting -CompanionTest -WayfinderPair "
          "-unattended -RenderOffscreen -WaymarkTest -Deterministic -benchmark -fps=60 -multihome=127.0.0.1",
          "GENESIS_ISLAND digest=84a44bd3"]
    for f,yaw,dist,x in [(65,0.,330.,.5),(131,76.,225.,.64),(151,76.,223.,.64),(219,.01,330.,.5)]:
        text.append(f"GAZE_GREETING_FRAME f={f} yaw={yaw} gap={dist} "
                    f"heads={[(1.-x,.23),(x,.23)]} hands={[(.50,.5),(.51,.5)]}")
    text+=["GAZE_GREETING_RETURN peer_excursion_cm=0.15 shots=0","GAZE_GREETING PASS frame=225",
           "GAZE_GREETING_SETTINGS PASS","Log file closed,"]
    return "\n".join(text)


class GreetingTests(unittest.TestCase):
    def test_pair(self):
        a=example()
        self.assertEqual(inspect(a)["view"][1]["head_gap_percent"],28.)
        shots="\n".join(f'Tracing Screenshot "ScreenShot{i:05d}" taken with size: 1280 x 720' for i in range(90))
        b=a.replace("-GazeGreeting","-GazeGreeting -GazeFilm").replace("shots=0","shots=90\n"+shots)
        self.assertEqual(inspect(b)["captures"],90)
        with self.assertRaises(ValueError):
            inspect(b.replace("ScreenShot00035","ScreenShot00004"))

    def test_rejections(self):
        a=example()
        for old,new in [("127.0.0.1","other"),("84a44bd3","unknown"),("frame=225","frame=26"),
                        ("excursion_cm=0.15","excursion_cm=3."),("f=131","f=151"),
                        ("0.64, 0.23","0.37, 0.23"),("225.0","301.0"),("gap=330.0","gap=335.0"),
                        ("GAZE_GREETING_SETTINGS PASS",""),("76.0","42.0")]:
            with self.subTest(token=old):
                self.assertIn(old,a)
                with self.assertRaises(ValueError):
                    inspect(a.replace(old,new,1))
