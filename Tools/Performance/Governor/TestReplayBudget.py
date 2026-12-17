"""Small synthetic captures. No admission decisions or live telemetry."""
import unittest

from . import ReplayBudget as rb


class BudgetTests(unittest.TestCase):
    header = ["FrameTime", rb.USED, rb.BUDGET]

    def run_samples(self, values, **settings):
        return rb.replay(self.header, [["1000", str(n), "100"] for n in values],
                         trim=0, **settings)

    def test_single_spike_holds_and_recovers_by_stage(self):
        result = self.run_samples([72, 90, 83, 80, 70, 69, 68, 67], recovery_s=2)
        self.assertEqual(result["sampled_frames"], dict(normal=5, warning=2, critical=1, unknown=0))
        self.assertEqual(result["advisory_frames"], dict(normal=2, warning=3, critical=3, unknown=0))
        self.assertEqual(result["longest_critical_ms"], 1000)
        self.assertEqual(result["advisory_ms"]["critical"], 3000)
        self.assertEqual(result["peak_raw"], 1)

    def test_missing_values_separate_spans_and_break_recovery(self):
        result = self.run_samples([91, 0, 93, 84, "", 80, 80], recovery_s=2)
        self.assertEqual(result["critical_runs"], 2)
        self.assertEqual(result["advisory_frames"]["unknown"], 2)
        self.assertEqual(result["advisory_frames"]["critical"], 5)
        self.assertEqual(result["sampled_frames"]["critical"], 2)
        self.assertEqual(result["first_critical_raw"], 0)
        self.assertEqual(result["peak_raw"], 2)

    def test_dynamic_budget_and_edges(self):
        rows = [["20", "200", "100"], ["3", "80", "100"], ["5", "80", "80"],
                ["11", "80", "70"], ["1", "80", "0"], ["30", "80"], ["2", "40", "0"]]
        result = rb.replay(self.header, rows, trim=1)
        self.assertEqual(result["retained"], 5)
        self.assertEqual(result["peak_raw"], 3)
        self.assertGreater(result["peak_pct"], 100)
        self.assertEqual(result["sampled_ms"]["unknown"], 31)
        self.assertEqual(result["longest_critical_ms"], 16)
        self.assertEqual(result["advisory_ms"]["warning"], 3)
        self.assertEqual(sum(result["advisory_ms"].values()), result["interval_ms"])

    def test_unavailable_and_malformed(self):
        r = rb.replay(["FrameTime"], [["12"]], trim=0)
        self.assertEqual(r["status"], "NOT RUN")
        self.assertIsNone(r["peak_pct"])
        for row in (["0"], ["nan"], ["1", "-1"], ["1", "1", "inf"]):
            with self.assertRaises(ValueError):
                rb.replay(self.header, [row], trim=0)
        with self.assertRaises(ValueError):
            rb.replay(self.header + [rb.USED], [["10"]], trim=0)
        with self.assertRaises(ValueError):
            self.run_samples([1], critical=.5)
        with self.assertRaises(ValueError):
            rb.replay(self.header, [["1"]] * 10)


if __name__ == "__main__":
    unittest.main()
