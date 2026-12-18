"""Negative controls for the reader only. These logs provide no gameplay evidence."""
import unittest
from RestReport import inspect


def fixture(film=False):
    lines=["LogInit: Command Line: -FreeGaze -GazeProbe -GazeRest -RenderOffscreen -WaymarkTest "
           "-unattended -Deterministic -benchmark -fps=60"+(" -GazeFilm" if film else ""),
           "GENESIS_ISLAND digest=84a44bd3"]
    for f,z,roll,orbit,fov in (
        (0,38,0,0,90),(110,-9.12,0,0,90),(159,-12,0,0,90),(201,-12,0,70,90),
        (254,-12,0,0,90),(328,64,0,0,90),(388,16,0,0,90),(410,16,-3,0,90),
        (450,16,-.5,82,90),(453,16,-1,45,90),(510,16,0,0,18),(535,16,0,0,7),
        (574,16,-3,0,90),(582,24,0,0,90),(588,51,0,0,90),(650,64,0,0,90)):
        lines.append(f"GAZE_REST_MARK f={f} z={z} side=0 roll={roll} orbit={orbit} "
                     f"fov={fov} sit={int(110<=f<=254)} heading=0")
    for step in ("restAhead","restBinocular","restScope","restStow","restAhead"):
        lines.append(f"GAZE_PROBE {step} PASS")
    lines+=["GAZE_REST_AHEAD yaw=82 z=16 roll=-.5","GAZE_REST_AHEAD yaw=0 z=51 roll=0"]
    count=165 if film else 0
    lines.extend(f'Tracing Screenshot "ScreenShot{i:05d}" taken with size: 1014 x 550' for i in range(count))
    return "\n".join(lines+[f"GAZE_REST PASS frame=650 shots={count}","Log file closed,"])


class RestEvidence(unittest.TestCase):
    def test_reader(self):
        for film in (False,True):
            r=inspect(fixture(film))
            self.assertEqual(r["film_frames"],165 if film else 0)
            self.assertEqual(r["first_lowering_cm"],76.)

    def test_rejections(self):
        text=fixture(True)
        for source,replacement in [
                ("-FreeGaze","-FreeGaze -StockCamera"),("84a44bd3","other"),
                ("-GazeFilm","-GazeFilm -ExplorerCourse"),("restScope PASS","restScope FAIL"),
                ("restScope","restStow"),("00009","00008"),("shots=165","shots=164"),
                ("z=-9.12","z=38"),("orbit=70","orbit=0"),("heading=0","heading=-1"),
                ("roll=-3","roll=0"),("orbit=45 fov=90","orbit=45 fov=18"),
                ("yaw=82","yaw=85"),("yaw=0 z=51","yaw=0 z=62"),
                ("f=650","f=328"),("roll=0","roll=NaN"),("Log file closed,","")]:
            with self.subTest(source=source):
                self.assertIn(source,text)
                with self.assertRaises(ValueError):
                    inspect(text.replace(source,replacement,1))
