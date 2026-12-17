"""python -B -m unittest Tools.Performance.Observatory.TestOutlier"""
import io
import json
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from Tools.Performance.Observatory import Outlier as O
from Tools.Performance.Qualification.Capture import pace


class OutlierTest(unittest.TestCase):
    def setUp(self):
        self.header = ["EVENTS", "FrameTime", O.SKINNING, O.WAIT, "GPU/Private", "GPU/X",
                       "RHI/DrawCalls", "UnrelatedPrivateName"]
        self.rows = [["PrivateEvent", "50", "0", "", "1", "2", "123", "secret"] for _ in range(60)]
        self.rows[11][2] = "140"
        self.rows[12][3] = "150"
        self.rows[13][1] = "180"
        self.rows[22][4:6] = ["0", "0"]
        dt = [float(x[1]) for x in self.rows]
        self.opening = dict(raw=60, anchors=[(0, 0), (9, 2), (30, 5), (43, 8), (59, 12)],
                            after_release=dict(begin_raw=10, end_exclusive=28, pacing=pace(dt[10:28], 60)),
                            whole=dict(pacing=pace(dt[5:-5], 60)), scope_coverage={})

    def report(self):
        return O.measure(self.header, self.rows, self.opening)

    def test_scope_peaks_remain_separate(self):
        r = self.report()
        self.assertEqual((r["peak_raw"], r["most_gpu_zeros_raw"]), (13, 22))
        self.assertEqual(r["release_fields"][O.SKINNING]["peak_raw"], 11)
        self.assertEqual(r["release_fields"][O.WAIT]["peak_raw"], 12)
        self.assertEqual(r["context"][3]["from_ms"], 150)
        self.assertEqual(r["context"][3]["through_ms"], 330)
        self.assertEqual(len(r["context"]), 14)
        self.assertNotIn("Private", json.dumps(r, allow_nan=False))
        self.assertNotIn("secret", json.dumps(r))

    def test_coverage_preserves_absence_blanks_and_zero_fill(self):
        self.assertIn(O.DELAY, self.report()["absent"])
        self.rows[12][3] = "0"
        counters = self.report()["release_fields"][O.WAIT]
        self.assertEqual(counters, dict(blank=17, zero=1, positive=None, peak_raw=None))

    def test_ambiguous_or_partial_gpu_coverage_has_no_landmark(self):
        for cell in ("0", ""):
            self.rows[13][4:6] = ["0", cell]
            self.assertIsNone(self.report()["most_gpu_zeros_raw"])
        self.rows[13][4:6] = ["1", "2"]
        self.rows[22][4:6] = ["1", "2"]
        self.assertIsNone(self.report()["most_gpu_zeros_raw"])

    def test_context_clipped_to_release_window(self):
        self.rows[22][4:6] = ["1", "1"]
        self.rows[27][4:6] = ["0", "0"]
        self.rows[9][2] = "999"
        self.rows[28][3] = "999"
        result = self.report()
        self.assertEqual([r["raw"] for r in result["context"]], [*range(10, 17), *range(24, 28)])
        self.assertNotIn("999", json.dumps(result["context"]))

    def test_invalid_or_ambiguous_values(self):
        for col, bad in ((1, "0"), (1, ""), (2, "NaN"), (3, "-2"), (4, "inf"), (6, "1.2")):
            row = self.rows[20]
            old, row[col] = row[col], bad
            with self.assertRaises(ValueError):
                self.report()
            row[col] = old
        for duplicate in ("FrameTime", O.SKINNING, "GPU/X"):
            self.header.append(duplicate)
            with self.assertRaises(ValueError):
                self.report()
            self.header.pop()

    def test_reject_wind_overlap_and_partial_window(self):
        self.opening["anchors"][2] = (27, 5)
        with self.assertRaises(ValueError):
            self.report()
        self.opening["anchors"][2] = (30, 5)
        for boundary in (27, 29):
            self.opening["after_release"]["end_exclusive"] = boundary
            with self.assertRaises(ValueError):
                self.report()

    def test_opening_failure_stops_projection(self):
        profile = Mock()
        with patch.object(O.Opening, "check", side_effect=ValueError) as gate:
            with self.assertRaises(ValueError):
                O.read("log", profile)
            gate.assert_called_once_with("log", profile, wren=True, settled=True)
        profile.open.assert_not_called()

    def test_late_header_and_changed_archive(self):
        profile = Mock()
        stable = SimpleNamespace(st_dev=1, st_ino=2, st_size=3, st_mtime_ns=4)
        changed = SimpleNamespace(st_dev=1, st_ino=2, st_size=3, st_mtime_ns=5)
        profile.stat.side_effect = [stable]*5 + [changed]
        csv = "\n".join(",".join(r) for r in [self.header[:3], *self.rows, self.header,
                                                ["[HasHeaderRowAtEnd]", "1"]])
        profile.open.side_effect = [io.StringIO(csv), io.StringIO(csv)]
        with patch.object(O.Opening, "check", return_value=self.opening):
            self.assertEqual(O.read("log", profile)["most_gpu_zeros_raw"], 22)
            with self.assertRaises(ValueError):
                O.read("log", profile)


if __name__ == "__main__":
    unittest.main()
