"""Frame-limited phase sensitivity of an asynchronous observation schedule."""
import unittest

from . import Cadence
from .ReplayBudget import BUDGET, USED


class CadenceChecks(unittest.TestCase):
    header = ["FrameTime", USED, BUDGET]

    def test_one_short_observed_spike(self):
        rows = [["10", "84", "100"] for _ in range(401)]
        for i in range(200, 205):
            rows[i][2] = "92"
        report = Cadence.sweep(self.header, rows, 0)
        self.assertEqual(report["reference"]["longest_critical_ms"], 50)
        self.assertEqual([r["any_critical"] for r in report["phase_sweep"]], [5, 20, 50, 100])

    def test_missing_and_trim_are_never_filled(self):
        rows = [["10", "95", "100"]] + [["10", "0", "0"]]*5 + [["10", "92", "100"]]
        for r in Cadence.sweep(self.header, rows, 1)["phase_sweep"]:
            self.assertEqual((r["with_data"], r["missing_attempts"]), (0, r["attempts"]))
            self.assertIsNone(r["worst_underread_pp"])

    def test_stall_never_catches_up(self):
        report = Cadence.sweep(self.header, [["2100", "91", "100"]]*4, 0)
        for r in report["phase_sweep"]:
            self.assertEqual((r["any_critical"], r["min_attempts"], r["max_attempts"]), (100, 3, 4))
            self.assertEqual(r["attempts"], 301)

    def test_ambiguous_or_sub_tick(self):
        for columns, value in ((self.header+[BUDGET], "10"), (self.header, ".00001")):
            with self.assertRaises(ValueError):
                Cadence.sweep(columns, [[value, "1", "1"]], 0)


if __name__ == "__main__":
    unittest.main()
