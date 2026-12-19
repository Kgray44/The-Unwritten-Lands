import math
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Radiance"))
from Coverage import phase_error, projected, trial


class BenchTrial(unittest.TestCase):
    def test_front(self):
        self.assertAlmostEqual(projected(1280), 1.303, places=2)
        self.assertEqual(trial(projected(1280), 6), 2.)
        for w in (2560, 3840):
            self.assertEqual(projected(w), trial(projected(w), 6))

    def test_gauges_contacts_and_caps(self):
        last = 0
        for i in range(1, 8001):
            p = i/1000
            q = trial(p, 6)
            self.assertTrue(p <= q <= 1.65*p + 1e-12)
            self.assertTrue(last <= q <= last+.001651)
            self.assertAlmostEqual(trial(p, 6, .75), .75*q)
            self.assertEqual(trial(p, 0), p)
            self.assertEqual(trial(p, 12), p)
            self.assertEqual(trial(p, 6, gap_px=0), p)
            self.assertLessEqual(trial(p, 6, gap_px=.1), p+.1)
            last = q

    def test_phase_and_depth(self):
        near = projected(1280, 400)
        far = projected(1280, 750)
        self.assertGreater(near, far)
        self.assertGreater(phase_error(far), .001)
        self.assertLess(phase_error(far, True), 1e-12)
        self.assertLess(phase_error(trial(projected(1280), 6)), phase_error(projected(1280)))
        # Negative control. A near-two-pixel line can get noisier.
        self.assertGreater(phase_error(trial(projected(1920), 6, target=2.2, band=.18)),
                           phase_error(projected(1920)))
        self.assertGreater(phase_error(trial(projected(1920), 6), angle=30),
                           phase_error(projected(1920), angle=30))
        with self.assertRaises(ValueError):
            trial(math.nan, 6)


if __name__ == "__main__":
    unittest.main()
