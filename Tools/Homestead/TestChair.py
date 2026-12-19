"""Independent failures for the optional private chair evidence reader."""
import unittest

from VerifyFurnished import chair_correction


def samples():
    log = ["HOME_CONTROL F8 accepted chair behind walker",
           "HOME_VIEW before=1 first=1 yaw=-61.250", "HOME_VIEW before=0 first=0 yaw=-61.250"]
    for when, step in enumerate((41, 44, 44, 75)):
        log.append(f"HOME_CLOTH step={step} time={when}.0 triangles=3100 board=0 posts=0 seat=0")
    log.extend(("HOME_CANCEL step=75 time=3.0 eye_cm=34.29 amount=0.3947 weight=1.0000",
                "HOME_CANCEL step=76 time=3.1 eye_cm=44.30 amount=0.2500 weight=0.2500",
                "HOME_CANCEL step=77 time=3.5 eye_cm=64.18 amount=0.0000 weight=0.0000"))
    return "\n".join(log)


class ChairTest(unittest.TestCase):
    def test_measured_transition(self):
        self.assertEqual(chair_correction(samples()), (4, 3100))

    def test_garment(self):
        for field in ("board", "posts", "seat"):
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, "intersections"):
                chair_correction(samples().replace(field+"=0", field+"=1", 1))

    def test_evidence(self):
        for before, after in (("step=41", "step=44"), ("step=75", "step=44"),
                              ("first=0", "first=1"), ("-61.250", "61.250"),
                              ("time=2.0", "time=1.0"), ("3100", "0"), ("F8", "F9"),
                              ("44.30", "64.18"), ("0.2500", "0.0000"), ("seat=0", "seat=nan")):
            with self.subTest(before=before), self.assertRaises(ValueError):
                chair_correction(samples().replace(before, after, 1))


if __name__ == "__main__":
    unittest.main()
