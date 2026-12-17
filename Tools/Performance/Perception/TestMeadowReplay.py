"""Offline denial, conservation and O02 cross-checks. No engine or private inputs."""
from math import pi
import unittest

from .MeadowForecast import (Delta, HORIZON, Job, MAX_COLD, MAX_FRAMES, MAX_WARM,
                             Pose, RESERVE, Shadow, Stock, TTL, desired, forecast)
from .MeadowReplay import COSTS, b05, observations, pan, replay, verify_sources
from .MeadowReplay import SOURCE_SETS, source_set


class MeadowChecks(unittest.TestCase):
    def test_coherent_source_inputs(self):
        old, current = SOURCE_SETS["072"], SOURCE_SETS["073"]
        for version, fields in SOURCE_SETS.items():
            self.assertEqual(source_set(*fields), version)
        for bad in ((old[0], current[1], current[2]), (current[0], old[1], current[2]),
                    (*current[:2], None), (*current[:2], "changed")):
            with self.assertRaises(ValueError):
                source_set(*bad)

    def test_revision_and_sparse_receipts(self):
        verify_sources()
        host, sky = dict(observations()).values()
        self.assertEqual(host["counts"], [46, 51, 58])
        self.assertEqual(host["observed"], [46, 52, 58])
        self.assertEqual(sky["counts"], sky["observed"])
        self.assertEqual((host["frames"], sky["frames"]), (67, 908))

    def test_fixed_cost_o02_stock(self):
        # O02-Meadow and O01-MeadowCoverage, no C++ binary required.
        for radius, costs, expected in (
            (4800, COSTS, (420, 408, 14, 64, 9, 32, 0, 69)),
            (6200, COSTS, (600, 578, 26, 92, 9, 68, 0, 366)),
            (6200, (50, 700, 300), (600, 578, 26, 92, 214, 155, 0, 534)),
        ):
            r = replay(b05(), radius, costs, predict=False, warm=False)
            self.assertEqual(tuple(r[k] for k in ("added", "retired", "peak_remove", "peak_live",
                                                   "over_budget", "queued_ticks", "near_missing",
                                                   "forward_missing")), expected)
            self.assertEqual(r["fallback"], r["added"])
            self.assertIsNone(r["precision"])

    def test_shadow_cannot_change_timeline(self):
        original = replay(b05(), 6200, predict=False, warm=False)
        for latency, warm in ((200_000, False), (200_000, True), (500_000, True), (1_500_000, True)):
            r = replay(b05(), 6200, latency=latency, warm=warm)
            self.assertEqual(r["key_trace"], original["key_trace"])
            self.assertEqual(r["invalid"], 9)
            self.assertEqual(r["issued"], r["hits"]+r["late"]+r["cancelled"]+r["unused_at_end"])
            self.assertEqual(r["fallback"]+r["hits"]+r["warm_hits"], r["added"])
            self.assertLessEqual(r["peak_jobs"], MAX_COLD)
            self.assertLessEqual(r["peak_reserved_bytes"], (MAX_COLD+MAX_WARM)*RESERVE)
            if latency > HORIZON:
                self.assertEqual(r["hits"], 0)

    def test_pan_and_cache_ablation(self):
        cache, both = replay(pan(), predict=False), replay(pan())
        self.assertEqual(both["key_trace"], cache["key_trace"])
        self.assertEqual((both["hits"], both["warm_hits"], both["fallback"]), (23, 63, 2))
        self.assertEqual(cache["fallback"], 25)
        self.assertLess(both["preparation_count"], both["added"])
        self.assertGreater(both["preparation_count"], cache["preparation_count"])

    def test_negative_coordinates_and_stationary(self):
        origin = Pose(0, -1200, -.1, 0)
        translated = Pose(0, 0, 1199.9, 0)
        self.assertEqual({(x+1, y+1) for x, y in desired(origin, 4800)}, set(desired(translated, 4800)))
        still = replay([origin, Pose(100_000, -1200, -.1, 0)])
        self.assertIsNone(still["preparation_recall"])
        self.assertEqual(still["issued"], 0)

    def test_invalid_and_angle_wrap(self):
        a = Pose(0, 0, 0, pi-.02)
        self.assertIsNotNone(forecast(a, Pose(100_000, 0, 0, -pi+.02), 4800))
        for b in (Pose(100_000, 0, 0, 0), Pose(100_000, 0, 0, pi, cut=True),
                  Pose(100_000, 0, 0, pi, epoch=1), Pose(250_001, 0, 0, pi),
                  Pose(100_000, 100000, 0, pi), Pose(1, 0, 0, pi)):
            self.assertIsNone(forecast(a, b, 4800))
        with self.assertRaises(ValueError):
            replay([a, a])
        with self.assertRaises(ValueError):
            replay([a, Pose(100_000, 0, 0, 0, epoch=2)])
        with self.assertRaises(ValueError):
            replay([a], radius=6201)
        with self.assertRaises(ValueError):
            replay(Pose(i, 0, 0, 0) for i in range(MAX_FRAMES+1))
        with self.assertRaises(ValueError):
            Pose(0, 0, float("nan"), 0)

    def test_demand_at_ready_and_expiry(self):
        origin = Pose(0, 0, 0, 0)
        stock = Stock(origin, 4800, COSTS)
        key = (4, 0)
        for age, latency, counts in (
            (200_000, 200_000, (1, 0, 0)),
            (199_999, 200_000, (0, 1, 0)),
            (HORIZON, 200_000, (1, 0, 0)),
            (HORIZON+1, 200_000, (0, 0, 1)),
        ):
            shadow = Shadow(latency)
            shadow.jobs[key] = Job(0, latency)
            shadow.update(Pose(age-100_000, 0, 0, 0), Pose(age, 0, 0, 0), stock, Delta((key,)))
            self.assertEqual((shadow.hits, shadow.late, shadow.cancelled), counts)

    def test_warm_expiry_and_generation(self):
        stock = Stock(Pose(0, 0, 0, 0), 4800, COSTS)
        for tick, epoch, hits in ((TTL, 0, 1), (TTL+1, 0, 0), (100_000, 1, 0)):
            shadow = Shadow(200_000)
            shadow.pool[(9, 0)] = TTL
            shadow.update(Pose(tick-100_000, 0, 0, 0), Pose(tick, 0, 0, 0, epoch=epoch),
                          stock, Delta(((9, 0),)))
            self.assertEqual(shadow.reused, hits)

    def test_cut_does_not_release_unfinished_work(self):
        stock = Stock(Pose(0, 0, 0, 0), 4800, COSTS)
        shadow = Shadow(300_000)
        shadow.jobs[(0, 0)] = Job(0, 300_000)
        a, b = Pose(0, 0, 0, 0), Pose(100_000, 0, 0, 0, cut=True)
        shadow.update(a, b, stock, Delta(((0, 0),)))
        self.assertTrue(shadow.jobs[(0, 0)].cancelled)
        shadow.update(b, Pose(300_000, 0, 0, 0), stock, Delta())
        self.assertFalse(shadow.jobs)
        self.assertEqual((shadow.cancelled, shadow.hits), (1, 0))

    def test_burst_and_negative_result(self):
        stock = Stock(Pose(0, 0, 0, 0), 4800, (1501, 300, 120))
        self.assertEqual(len(stock.tick(Pose(10_000, 50000, 0, 0)).added), 1)
        both = replay(b05())
        self.assertGreater(both["preparation_count"], both["added"])
        self.assertEqual((both["issued"], both["hits"], both["warm_hits"]), (344, 164, 81))


if __name__ == "__main__":
    unittest.main()
