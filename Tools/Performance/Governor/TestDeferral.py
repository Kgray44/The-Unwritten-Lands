"""In-memory tests of the settled release observation and its controls."""
import io
import json
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from Tools.Performance.Qualification.Capture import pace
from . import Deferral as D


class DeferralTests(unittest.TestCase):
    def setUp(self):
        self.h = ["EVENTS", "FrameTime", D.Budget.USED, D.Budget.BUDGET, "Private"]
        self.rows = [["secret", "25", "60", "100", "private"] for _ in range(160)]
        self.opening = dict(raw=160, recipe=5, scope_coverage={},
                            anchors=[(0, 0), (55, 2), (116, 5), (130, 8), (159, 12)],
                            whole=dict(pacing=pace([25]*150, 60)),
                            phases=dict(released=dict(begin_raw=55, end_exclusive=116)),
                            after_release=dict(begin_raw=56, end_exclusive=96,
                                               pacing=pace([25]*40, 60)))

    def replay(self):
        return D.measure(self.h, self.rows, self.opening)

    def test_threshold_and_latch_stay_distinct_through_restore(self):
        self.rows[5][2] = "90"
        self.rows[6][2] = "85"
        self.rows[7][2] = "0"
        self.rows[130][1:3] = ["35", "86"]
        self.rows[131][1:3] = ["15", "75"]
        r = self.replay()
        win = r["retained"]
        self.assertEqual(win["gauge_rows"], dict(normal=145, warning=3, critical=1, unknown=1))
        self.assertEqual(win["advisory_rows"]["critical"], 149)
        self.assertEqual(win["held_only_critical"], 148)
        self.assertEqual(win["gauge_over_33_3_ms"]["warning"], 1)
        self.assertEqual(win["over_33_3_ms"]["critical"], 1)
        self.assertEqual(win["held_only_critical_over_33_3_ms"], 1)
        self.assertEqual(win["peak_gauge"], "warning")
        self.assertEqual(win["peak_level"], "critical")
        self.assertEqual(r["phases"]["restored"]["held_only_critical"], 25)
        self.assertEqual(sum(p["known"] for p in r["phases"].values()), win["known"])
        self.assertEqual(sum(p["identity_rows"] for p in r["phases"].values()), win["identity_rows"])

    def test_actual_crossing_and_missing_slow_frames(self):
        self.rows[105][1:3] = ["35", "95"]
        self.rows[106][1:3] = ["35", ""]
        self.rows[107][1] = "5"
        win = self.replay()["released"]
        self.assertEqual(win["gauge_over_33_3_ms"]["critical"], 1)
        self.assertEqual(win["gauge_over_33_3_ms"]["unknown"], 1)
        self.assertEqual(win["held_only_critical_over_33_3_ms"], 0)
        self.opening["anchors"][3] = (116, 8)
        with self.assertRaises(ValueError):
            self.replay()

    def test_marker_and_wind_never_extend_first_second(self):
        self.rows[55][2] = "75"
        self.rows[96][2] = "90"
        self.rows[116][2] = "0"
        r = self.replay()
        self.assertEqual(r["marker"]["warning_or_critical_rows"], 1)
        self.assertEqual(r["after_release"]["advisory_rows"],
                         dict(normal=0, warning=40, critical=0, unknown=0))
        self.assertEqual(r["after_release"]["maximum_pct"], 60)
        self.assertEqual(r["released"]["advisory_rows"]["critical"], 20)
        self.assertEqual(r["released"]["known"], 61)
        self.assertEqual(r["retained"]["known"], 149)
        self.assertEqual(r["retained"]["identity_rows"], 150)
        self.assertNotIn("private", json.dumps(r).lower())
        self.assertNotIn("secret", json.dumps(r))

    def test_one_history_from_trim_with_unknown_breaks(self):
        self.rows[4][2] = "95"
        self.rows[54][2] = "75"
        self.rows[56][2] = ""
        self.rows[57][3] = "0"
        self.rows[58] = self.rows[58][:2]
        r = self.replay()
        self.assertEqual(r["retained"]["advisory_rows"]["critical"], 0)
        self.assertEqual(r["marker"]["peak_level"], "warning")
        self.assertEqual(r["after_release"]["known"], 37)
        self.assertEqual(r["after_release"]["warning_or_critical_rows"], 37)
        self.assertEqual(r["after_release"]["advisory_rows"]["unknown"], 3)
        self.assertEqual(r["after_release"]["identity_ms"], 1000)

    def test_unknown_hitch_and_negative_result(self):
        self.rows[59][1:3] = ["35", "0"]
        self.rows[60][1] = "15"
        self.opening["after_release"]["pacing"] = pace(
            [float(r[1]) for r in self.rows[56:96]], 60)
        r = self.replay()["after_release"]
        self.assertIsNone(r["peak_pct"])
        self.assertEqual(r["over_33_3_ms"]["unknown"], 1)
        self.assertEqual(r["warning_or_critical_rows"], 0)
        self.assertEqual(r["advisory_rows"]["normal"], 39)
        self.h[2] = "no-local-gauge"
        r = self.replay()
        self.assertEqual(r["status"], "NOT RUN")
        self.assertIsNone(r["retained"]["maximum_pct"])

    def test_deny_ambiguous_gauges_or_timing_drift(self):
        for key in (D.Budget.USED, D.Budget.BUDGET, "EVENTS"):
            with self.assertRaises(ValueError):
                D.measure(self.h + [key], self.rows, self.opening)
        for bad in ("-1", "nan", "inf"):
            self.rows[5][2] = bad
            with self.assertRaises(ValueError):
                self.replay()
        self.rows[5][2] = "80"
        self.opening["after_release"]["end_exclusive"] = 95
        with self.assertRaises(ValueError):
            self.replay()

    def archives(self):
        log, profile = Mock(), Mock()
        stable = SimpleNamespace(st_dev=1, st_ino=2, st_size=3, st_mtime_ns=4)
        profile.stat.return_value = log.stat.return_value = stable
        log.open.return_value = io.StringIO("synthetic")
        profile.open.return_value = io.StringIO("\n".join(",".join(r) for r in
            [self.h[:2], *self.rows, self.h, ["[HasHeaderRowAtEnd]", "1"]]))
        return log, profile

    def test_traces_are_denied_even_without_the_launch_flag(self):
        with patch.object(D.Opening, "check") as gate:
            for line in ("-PairTrace", "GENESIS_PAIR_TRACE start", "Cmd: Trace.Stop"):
                log, profile = self.archives()
                log.open.return_value = io.StringIO(line)
                with self.assertRaisesRegex(ValueError, "Trace diagnostics"):
                    D.read(log, profile)
            gate.assert_not_called()
        self.rows[0][0] = "Cmd: Trace.Stop##4"
        with self.assertRaises(ValueError):
            self.replay()

    def test_route_gate_and_late_header(self):
        log, profile = self.archives()
        with patch.object(D.Opening, "check", side_effect=ValueError) as gate:
            with self.assertRaises(ValueError):
                D.read(log, profile)
            gate.assert_called_once_with(log, profile, wren=True, settled=True)
            profile.open.assert_not_called()
        with patch.object(D.Opening, "check", return_value=self.opening):
            self.assertEqual(D.read(*self.archives())["after_release"]["known"], 40)
            log, profile = self.archives()
            log.stat.side_effect = [log.stat.return_value]*2 + [Mock()]
            with self.assertRaises(ValueError):
                D.read(log, profile)


if __name__ == "__main__":
    unittest.main()
