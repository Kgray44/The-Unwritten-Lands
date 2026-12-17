import unittest

if __package__:
    from .SunMotion import simulate, sample, angle
else:
    from SunMotion import simulate, sample, angle


class Motion(unittest.TestCase):
    def test_authored_endpoints_and_short_arc(self):
        self.assertEqual(sample(0), ((9., 157.), 8., 0.))
        self.assertEqual(sample(8.5), ((-8., 193.), 0., .17))
        self.assertEqual(sample(18., True), sample(0))
        self.assertAlmostEqual(angle((0, -179), (0, 179)), 2.)

    def test_error_bounds_and_overlap(self):
        for reverse in (False, True):
            control = simulate(0., reverse)
            self.assertEqual(control["changes"], 85)
            self.assertEqual(control["max_error_deg"], 0.)
            self.assertGreater(control["both_positive_ticks"], 0)
            for threshold in (.05, .25, .5, 1.):
                run = simulate(threshold, reverse)
                self.assertTrue(run["settled"])
                self.assertLess(run["changes"], control["changes"])
                self.assertLess(run["max_error_deg"], threshold)
                self.assertEqual(run["both_positive_ticks"], control["both_positive_ticks"])


if __name__ == "__main__":
    unittest.main()
