"""Run with python -B Tools/TestMetrics.py. No Unreal session required."""

import json
from pathlib import Path
from runpy import run_path
import unittest

PieMetrics = run_path(str(Path(__file__).resolve().parents[1] /
                          "Content/Python/GenesisMetrics.py"))["PieMetrics"]


def collect(*durations_ns):
    now = 0
    metrics = PieMetrics(lambda: now)
    metrics.tick()
    for duration in durations_ns:
        now += duration
        metrics.tick()
    return json.loads(metrics.report().removeprefix("GENESIS_METRICS "))


class TestMetrics(unittest.TestCase):
    def test_first_callback_is_origin(self):
        self.assertEqual(collect()["route"], {"intervals": 0})
        route = collect(10_000_000, 30_000_000)["route"]
        self.assertEqual(route["intervals"], 2)
        self.assertEqual(route["median_ms"], 20)
        self.assertEqual(route["mean_hz"], 50)
        self.assertAlmostEqual(route["low_1pct_hz"], 1000 / 30)
        self.assertEqual(route["max_start_s_in_window"], 0.01)

    def test_nearest_rank_and_rounded_up_tail(self):
        route = collect(*(i * 1_000_000 for i in range(101, 0, -1)))["route"]
        self.assertEqual(route["p95_ms"], 96)
        self.assertEqual(route["p99_ms"], 100)
        self.assertAlmostEqual(route["low_1pct_hz"], 1000 / 100.5)

    def test_strict_hitch_thresholds(self):
        route = collect(33_300_000, 33_300_001, 50_000_000, 50_000_001)["route"]
        self.assertEqual(route["over_33_3_ms"], 3)
        self.assertEqual(route["over_50_ms"], 1)

    def test_startup_stays_in_full_route(self):
        data = collect(950_000_000, 80_000_000, 15_000_000)
        self.assertEqual(data["route"]["intervals"], 3)
        self.assertEqual(data["after_1s"]["intervals"], 1)
        self.assertEqual(data["after_1s"]["median_ms"], 15)
        self.assertEqual(collect(1_000_000_000, 1)["after_1s"]["intervals"], 1)

    def test_bad_clock_and_capacity_cannot_publish_partial_rates(self):
        for data in [collect(1, 0), collect(-1), collect(*([1] * 65537))]:
            self.assertIn("error", data)
            self.assertNotIn("route", data)

    def test_isolated_instances(self):
        first = PieMetrics(iter([10, 20]).__next__)
        second = PieMetrics()
        first.tick()
        second.tick()
        first.tick()
        self.assertIn('"intervals": 1', first.report())
        self.assertNotIn('"intervals": 1', second.report())


if __name__ == "__main__":
    unittest.main()
