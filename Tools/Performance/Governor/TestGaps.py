import json
import unittest

from . import Gaps as g


H = ["FrameTime", *g.LOCAL]
R = [*H, *g.SYSTEM, *g.DRAW, *g.WATER]
C = ["COUNTS/GPUMem/"+thread+"/Local"+name+"MB" for thread in ("RHIThread", "Private")
     for name in ("Used", "Budget")]


class Gaps(unittest.TestCase):
    def test_repeated_paired_draw_columns_keep_only_unambiguous_gauges(self):
        header = R+["DrawCall/Basepass"]*2+list(g.WATER)
        row = ["20", "7", "10", "0", "0", "40", "120", "1", "2", "3", "4", "5", "6"]
        result = g.account(header, [row], 0, paired_draws=True)
        self.assertTrue(result["ambiguous_water_draws"])
        self.assertEqual(result["groups"]["usable"]["water_other"], 1)
        self.assertEqual(result["groups"]["usable"]["rhi_positive"], 1)
        for h in (header[:-1], header+[g.DRAW[0]], header+[g.LOCAL[0]], header+[g.WATER[0]]):
            with self.assertRaises(ValueError):
                g.account(h, [row], 0, paired_draws=True)
        with self.assertRaises(ValueError):
            g.account(header, [row], 0)

    def test_trim_and_longest_by_duration(self):
        rows = [["40", "0", "0"], ["2", "", "1"], ["2", "1", "0"], ["4", "1", "2"],
                ["9", "0", "0"], ["3", "3", "2"], ["4", "0", "0"], ["40", "0", "0"]]
        report = g.account(H, rows, 1)
        self.assertEqual(report["local"], dict(positive=2, one_zero=1, both_zero=2, missing=1))
        self.assertEqual(report["unknown_runs"], 3)
        self.assertAlmostEqual(report["usable_ms_pct"], 700/24)
        self.assertEqual(report["longest_unknown"], dict(first_raw=4, last_raw=4, ms=9.,
                         before=dict(raw=3, pct=50.), after=dict(raw=5, pct=150.)))
        self.assertEqual(report["record_counts"], {"unavailable": 6})

    def test_absent_fields_and_truncated_rows(self):
        report = g.account(H[:1], [["2"], ["1"]], 0)
        self.assertEqual(report["local"]["missing"], 2)
        self.assertEqual(report["groups"]["unknown"]["all_four_zero"], 0)
        self.assertIsNone(report["longest_unknown"]["before"])
        self.assertIsNone(report["longest_unknown"]["after"])
        self.assertIsNone(g.account(H, [["10", "2", "3"]], 0)["longest_unknown"])
        self.assertEqual(g.account(H, [["2", "0"]], 0)["local"]["missing"], 1)

    def test_aligned_counters_are_independent(self):
        rows = [["2", "0", "0", "0", "0", "3", "4", "5", "4"],
                ["4", "0", "0", "", "0", "3", "0", "0", "0"], ["1", "1", "1"]]
        groups = g.account(R, rows, 0)["groups"]
        self.assertEqual(groups["unknown"], dict(rows=2, ms=6., at_least_25=0, all_four_zero=1, rhi_positive=1,
                                                water_zero=1, water_positive=1, water_other=0))
        self.assertEqual(groups["usable"]["water_other"], 1)

    def test_write_counts_pair_by_thread_without_leaking_its_name(self):
        rows = [["1", "1", "2", "1", "1", "0", "0"], ["2", "0", "0", "0", "0", "0", "0"],
                ["1", "1", "2", "1", "1", "1", "1"], ["1", "1", "2", "0", "1", "1", "0"],
                ["1", "0", "0", "1", "1", "0", "0"], ["1", "1", "2", "0", "0", "0", "0"],
                ["1", "0", "0", "1", "1", "1"]]
        r = g.account(H+C, rows, 0)
        self.assertEqual(r["record_counts"], dict(one_each=1, no_records=1, multiple_each=1, unbalanced=1,
                         records_without_usable_pair=1, conflict=1, incomplete=1))
        self.assertNotIn("Private", json.dumps(r))
        self.assertEqual(g.account(H+C[:1], rows[:1], 0)["record_counts"], {"incomplete": 1})

    def test_reject_invalid(self):
        for bad in ("-1", "nan", "inf", "1.5", "2147483648"):
            with self.assertRaises(ValueError):
                g.account(H+C, [["1", "1", "1", "1", "1", "0", bad]], 0)
        for header in (H+H, H+C+C, H+[g.WATER[0]]*2, H[1:]):
            with self.assertRaises(ValueError):
                g.account(header, [["1"]], 0)
        for row in (["0"], ["1", "-1"], [], ["1", "NaN"], ["1", "1", "1e-310"]):
            with self.assertRaises(ValueError):
                g.account(H, [row], 0)
        with self.assertRaises(ValueError):
            g.account(H, [["1"]]*10)
