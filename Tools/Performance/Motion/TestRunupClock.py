import unittest
from pathlib import Path

from RunupClock import patch, replay, step


class RunupTests(unittest.TestCase):
    def test_equal_elapsed(self):
        for rate in ((30,), (60,), (120,), (165,), (30, 165, 48, 60, 120)):
            ticks, old, new = replay(rate)
            self.assertEqual(ticks, 300)
            self.assertLess(old, 8.01)
            self.assertAlmostEqual(new, 24., delta=.002)

    def test_pause_reset_and_stall(self):
        self.assertEqual(step(-1., 42., 0.), 42.)
        self.assertEqual(step(10., 9., 0.), 10.)
        self.assertEqual(step(10., 9., -1.), 10.)
        self.assertEqual(step(10., 9., 20.), 9.)
        self.assertEqual(step(10., 20., .1), 20.)

    def test_proposal(self):
        diff = patch(Path(__file__).resolve().parents[3])
        self.assertIn("+    ApplyWeather(Time,Now,DeltaSeconds);", diff)
        self.assertIn("HighWater-FMath::Max(Elapsed,0.f)*.8f", diff)


if __name__ == "__main__":
    unittest.main()
