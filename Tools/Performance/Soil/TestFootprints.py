"""Deterministic arithmetic and wave-accounting checks. No UE or GPU required."""
import math
import unittest

from . import Footprints as model


class FootprintsTests(unittest.TestCase):
    def test_exact_zero_and_monotone_break(self):
        self.assertEqual(model.visible(.24), 1.)
        self.assertAlmostEqual(model.visible(.54), .5)
        self.assertGreater(model.visible(math.nextafter(.84, 0.)), 0.)
        self.assertEqual(model.visible(.84), 0.)
        for i in (2, 3):
            threshold = .84 / model.BANDS[i]
            self.assertEqual(model.kept(threshold*(1.-1e-8)), i+1)
            self.assertEqual(model.kept(threshold*(1.+1e-8)), i)
        for exponent in range(-200, 101):
            footprint = 10.**(exponent/40)
            weights = [model.visible(footprint*f) for f in model.BANDS]
            end = model.kept(footprint)
            self.assertIn(end, (2, 3, 4))
            self.assertEqual(weights, weights[:end]+[0.]*(4-end))

    def test_flat_normal_incidence_and_resolution(self):
        plane = model.Plane("overhead", 4, -90, 0, 90)
        for width in (400, 800):
            pixel = model.projector(plane, width, 400)
            for f in model.quad(pixel(0, 0), pixel(1, 0), pixel(0, 1), pixel(1, 1)):
                self.assertAlmostEqual(f, 8./width)
        # Camera looks horizontally toward an uphill plane z=-2+0.5*x.
        # At the optical centre the ray intersects at world (4,0,0).
        above = model.projector(model.Plane("ramp", 2, 0, 0, 90, .5), 80, 80)
        self.assertEqual(above(39.5, 39.5), (4., 0., 4.))
        # One quarter unit of right and downward offset gives (8/3, 2/3, -2/3).
        u, v, distance = above(49.5, 49.5)
        self.assertAlmostEqual(u, (8.-.14*2.)/3.)
        self.assertAlmostEqual(v, (2.+.19*2.)/3.)
        self.assertAlmostEqual(distance, math.sqrt(8.))

    def test_derivative_lanes_and_group_divergence(self):
        # Top, bottom, left, right finite differences are 1, 4, 3, sqrt(18).
        f = model.quad((0, 0), (1, 0), (0, 3), (4, 3))
        self.assertEqual(f, (3., math.sqrt(18.), 4., math.sqrt(18.)))
        lanes = [2]*31+[3]
        counts = model.Counts()
        counts.add(lanes)
        self.assertEqual(counts.summary()["group_omitted_pct"], 25.)
        self.assertEqual((counts.mixed, counts.both_zero, counts.last_zero), (1, 0, 1))
        full = model.Counts()
        full.add(lanes+[4]*32)
        self.assertEqual(full.summary()["group_omitted_pct"], 0.)
        self.assertGreater(full.summary()["lane_omitted_pct"], 0.)

    def test_clipping_and_invalid_cameras(self):
        result = model.analyze(model.Plane("sky", 2, 90, 5), 64, 64)
        for width in (32, 64):
            self.assertEqual(result[width]["complete"], 0)
            self.assertIsNone(result[width]["group_omitted_pct"])
            self.assertGreater(result[width]["excluded"], 0)
        for plane in (model.Plane("invalid", 0, -45, 0), model.Plane("invalid", 2, math.nan, 45),
                      model.Plane("invalid", 2, -45, 0, 180)):
            with self.assertRaises(ValueError):
                model.projector(plane, 64, 64)
        with self.assertRaises(ValueError):
            model.projector(model.VIEWS[0], 65536, 65536)

    def test_counts_distance_and_moving_tilt(self):
        history = {}
        first = model.analyze(model.VIEWS[-3], 640, 400, history)
        static = model.analyze(model.VIEWS[-3], 640, 400, history)
        moved = model.analyze(model.VIEWS[-2], 640, 400, history)
        for n in (32, 64):
            self.assertEqual(static[n]["overlap"], first[n]["complete"])
            self.assertEqual(static[n]["changed"], 0)
            self.assertGreater(moved[n]["changed"], 0)
            self.assertLessEqual(moved[n]["changed"], moved[n]["overlap"])
            for r in (first[n], moved[n]):
                self.assertEqual((r["complete"] + r["excluded"])*n, 6*50*64)
                self.assertEqual(r["stock"], 4*n*r["complete"])
                self.assertEqual(r["stock"]-r["group_bands"], n*(r["last_zero"]+r["both_zero"]))
                self.assertLessEqual(r["lane_bands"], r["group_bands"])
                self.assertLessEqual(r["group_bands"], r["stock"])
                for key in ("complete", "mixed", "stock", "lane_bands", "group_bands"):
                    self.assertEqual(r[key], sum(b[key] for b in r["range_m"].values()))


if __name__ == "__main__":
    unittest.main()
