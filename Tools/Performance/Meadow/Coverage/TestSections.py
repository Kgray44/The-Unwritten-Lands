"""python -B -m unittest Tools.Performance.Meadow.Coverage.TestSections"""
from math import pi, radians, sqrt
import unittest

from .Sections import FOV, HEADER, frames, measure, sections, sector


class TestSections(unittest.TestCase):
    def test_sector_area_across_tiled_plane(self):
        # Shift also cuts tiles through the eye. Each folded half is symmetric.
        for radius in (27.5, 38.4, 48, 49.6, 62):
            for angle in (*FOV, 180):
                for shift in (0, 4.32, 11.99):
                    value = 2*sum(sector(x-shift, x+12-shift, y, y+12, radius, angle)
                                  for x in range(-12, 84, 12) for y in range(0, 72, 12))
                    self.assertAlmostEqual(value, .5*radius**2*radians(angle), places=6)

    def test_side_and_radial_tangencies(self):
        self.assertEqual(sector(-12, 0, 0, 12, 62, 90), 0)
        self.assertAlmostEqual(sector(12, 24, 24, 36, 62, 90), 0)
        self.assertEqual(sector(48, 60, 0, 12, 48, 90), 0)
        self.assertAlmostEqual(sector(0, 12, 0, 12, 12, 90), 18*pi)
        self.assertAlmostEqual(sector(12, 24, 0, 12, 48, 90), 144)

    def test_nearest_point_inside_wedge(self):
        distance, (_, full, total) = sections(1800, 24, 48, 90)
        self.assertAlmostEqual(distance, 24*sqrt(2))
        self.assertGreater(full, 0)
        self.assertGreater(total, full)

    def test_blind_spot_and_cull_band(self):
        case = (4800, 72, 50, 300, 120, 0, 0)
        all_keys = {(i, j) for i in range(-5, 6) for j in range(-5, 6)}
        result = measure([(case, 0, all_keys-{(-3, -1), (3, 2)}), (case, 1, all_keys)])
        self.assertEqual(result["additions"], 2)
        self.assertEqual(result["nearest_any_m"], 24)
        self.assertEqual(result["near_overlap_ticks"], 1)
        self.assertEqual(result["near_center"] + result["far_center"], 0)
        view = result["views"][90]
        self.assertEqual(view["near_ticks"], 0)
        self.assertEqual(view["ticks_without_center_alarm"], 1)
        self.assertEqual(view["pre_fade_m2_s"], 0)
        self.assertGreater(view["fade_m2_s"], 0)
        self.assertEqual(view["fade_m2_s"], view["outside_center_proxy_m2_s"])

    def test_reject_missing_duplicate_and_wrong_direction(self):
        header = "\t".join(HEADER)
        first = "4800\t72\t50\t300\t120\t0\t0\t0\t0\t1\t0\t0"
        for rows in ([], [header, first], [header, first, first],
                     [header, first.replace("\t1\t", "\t-1\t")]):
            with self.assertRaises(ValueError):
                list(frames(iter(rows)))

    def test_complete_trial(self):
        def source():
            yield "\t".join(HEADER)
            for tick in range(600):
                r = tick%120
                yield "\t".join(map(str, [6200, 76, 50, 300, 120, 1, 1, tick,
                                           76*min(r, 120-r), 1 if r < 60 else -1, -2, 3]))

        trial = list(frames(source()))
        self.assertEqual(len(trial), 600)
        self.assertEqual(trial[-1][1:], (599, {(-2, 3)}))
