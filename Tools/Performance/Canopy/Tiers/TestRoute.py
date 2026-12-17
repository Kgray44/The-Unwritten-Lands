"""Run with python -B -m unittest Tools.Performance.Canopy.Tiers.TestRoute"""
from io import StringIO
import math
from pathlib import Path
import unittest
from unittest.mock import MagicMock

import numpy as np

from .Route import pose, profiles, read, route, trial


class TestRoute(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.shape = profiles()

    def test_authored_outer_profile(self):
        self.assertEqual(self.shape["faces"], [21108, 2738, 440])
        self.assertAlmostEqual(self.shape["height_m"], 10., places=2)
        for actual, expected in zip(self.shape["max_outer_delta_m"], (.292, 1.761, 1.745), strict=True):
            self.assertAlmostEqual(actual, expected, places=3)

    def test_turns(self):
        for start in range(0, 600, 120):
            self.assertEqual(pose(start), (0., 1))
            self.assertAlmostEqual(pose(start+60)[0], 43.2)
            self.assertEqual(pose(start+60)[1], -1)
            self.assertEqual(pose(start+119), (.72, -1))
            for n in range(start, start+120):
                self.assertAlmostEqual(pose(n+1)[0] - pose(n)[0], .72*pose(n)[1])

    def test_sticky_boundaries(self):
        self.assertTrue(trial(False, 162, 61.44, 1.6, math.radians(1.6)))
        self.assertFalse(trial(False, 161.999, 60))
        self.assertTrue(trial(True, 151, 76.8, 2, math.radians(2)))
        self.assertFalse(trial(False, 151, 76.8, 2, math.radians(2)))
        for d, size, shift, speed in [(150, 40, 1, 1), (180, 77, 1, 1),
                                      (190, 40, 2.01, 1), (250, 40, 1, 2.01)]:
            self.assertFalse(trial(True, d, size, shift, math.radians(speed)))

    def test_zoom_and_near_protection(self):
        rows = np.array([[300., 0., 0., 1., 1., 1.], [0., 15., 0., .5, .5, .5]])
        original = rows.copy()
        wide = route(np.zeros(12), rows, self.shape, 110)
        narrow = route(np.zeros(12), rows, self.shape, 45)
        self.assertEqual(wide["guarded_lod2"]["mean_far"], 1)
        self.assertEqual(wide["guarded_lod2"]["mean_far_in_view"], .5)
        self.assertEqual(wide["guarded_lod2"]["turn_tick_changes"], 0)
        self.assertEqual(narrow["guarded_lod2"]["mean_far"], 0)
        self.assertTrue(np.array_equal(original, rows))

    def test_bad_input(self):
        path = MagicMock(spec=Path)
        path.stat.return_value.st_size = 64
        path.open.return_value = StringIO("1 2\n3 4\n")
        with self.assertRaises(ValueError):
            read(path)
        path.stat.return_value.st_size = 1024*1024+1
        with self.assertRaises(ValueError):
            read(path)
        path.open.assert_called_once()
