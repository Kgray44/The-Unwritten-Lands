from contextlib import redirect_stdout
from io import StringIO
import unittest
import Diameters
from test_probes import fixture


def records(active):
    return fixture(active)+"\n"+"\n".join(
        f"LANDSCAPE diameters frame={frame} sample={i} world=15 simple=15 pawn=15 direct=15 scene_sweep=15 body_sweep=15"
        for frame in (26,365) for i in range(16))


class TestDiameter(unittest.TestCase):
    def test_hold(self):
        a,b=records(0),records(1)
        with redirect_stdout(StringIO()) as log:
            Diameters.inspect_pair(a,b)
            Diameters.inspect_pair(*(t.replace("world=4 ","world=-2 ") for t in (a,b)))
            self.assertIn("15 /16 FAIL",log.getvalue())
            for change in ("world=15","simple=15","pawn=15","direct=15","scene_sweep=15","body_sweep=15",
                           "world=4 ","sample=6 ","shift_cm=0.00000","diameters frame=26"):
                with self.subTest(token=change),self.assertRaises(ValueError):
                    Diameters.inspect_pair(a,b.replace(change,change.split("=")[0]+"=2",1))


if __name__=="__main__":
    unittest.main()
