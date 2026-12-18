"""Synthetic checks for the console/PIE log reader only."""
import unittest
from MotionReport import measure, OPTICS


def sample():
    lines = [f"GAZE_PROBE {name} PASS" for name in OPTICS]
    lines += ["GAZE_LOWER_COMPARE samples=33 cm=0.000 deg=0.0000"] + ["GAZE_GRADE phase=0.5"]*4
    lines += [f"GAZE_EXCHANGE fov={angle} predicted=22 white={white} left={left} error=0.000"
              for angle,white,left in ((30,.4,5),(23,.07,1),(22.03,.002,.03),(22,0,0),(22,0,0))]
    return "\n".join([*lines,"GAZE_RESTORE PASS frame=432","LogExit: Exiting.","Log file closed,"])


class Optics(unittest.TestCase):
    def test_complete(self):
        self.assertEqual(measure(sample())["probes"],35)

    def test_incomplete_or_invalid(self):
        for old,new in (("offset PASS","offset FAIL"), ("gradeEnd PASS","missing"),
                        ("white=0.07","white=0.6"), ("white=0 left=0","white=0.01 left=0"),
                        ("error=0.000","error=72.000"), ("Log file closed,",""),
                        ("samples=33","samples=29"), ("frame=432","frame=350")):
            with self.subTest(old=old):
                self.assertIn(old,sample())
                with self.assertRaises(ValueError):
                    measure(sample().replace(old,new))
