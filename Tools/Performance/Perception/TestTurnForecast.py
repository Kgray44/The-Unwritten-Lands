"""Synthetic four-leg sprint observations for TurnForecast. No Unreal or file IO."""
import json
from copy import deepcopy
from math import radians
import unittest

from . import MeadowForecast as F, TurnForecast as T


def encode(key):
    return 1+(key[0]+50)*101+(key[1]+50)


def sprint():
    # Generate a 10 Hz stock example, sampled by an independent 60 Hz observer.
    # The camera trails the reversal by two ticks. No real billable work is implied.
    stock = F.Stock(F.Pose(0, -325, 0, 0), 4800, (50, 300, 120))
    rows, legs, cuts = [], [], []
    seen, previous = set(), set()
    peak = added = removed = returns = population = 0
    for tick in range(T.TOTAL+1):
        i, offset = divmod(max(tick-1, 0), T.LEG)
        direction = 1 if i % 2 == 0 else -1
        x = round(min(tick % 720, 720-tick % 720)*760/60, 2)
        facing = -direction if i and offset < 2 else direction
        yaw = 0 if facing == 1 else -180
        eye = x-325*facing
        if tick % 6 == 1:
            stock.tick(F.Pose(round(tick*1_000_000/60), eye, 0, radians(yaw)))
        live = stock.live.copy()
        new, gone = live-previous, previous-live
        if tick:
            added += len(new)
            removed += len(gone)
            returns += len(new & seen)
        seen |= new
        peak = max(peak, len(live))
        population += len(live)
        rows.append([tick, eye, 0, yaw, sorted([encode(k) for k in new]+[-encode(k) for k in gone])])
        if i and offset < 3:
            before &= live
            if offset == 2:
                cuts.append(dict(tick=tick, live=len(live), retained=len(before)))
        if tick and tick % T.LEG == 0:
            legs.append(dict(tick=tick, leg=i+1, yaw=abs(yaw), aligned=T.LEG-(2 if i else 0),
                             batches=len(live), returns=returns, exact=returns, x_cm=x, max_gap_cm=325, max_y_cm=0))
            before = live.copy()
        previous = live
    census = dict(samples=len(rows), initial=len(rows[0][-1]), final=len(previous), peak=peak, distinct=len(seen),
                  added=added, removed=removed, replaced=0, returns=returns, exact=returns, changed=0,
                  valid_bounds=population, unknown_bounds=0)
    return rows, census, legs, cuts


class Forecast(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.route = sprint()

    def test_models(self):
        original = deepcopy(self.route)
        report = T.evaluate(*self.route)
        self.assertEqual(self.route, original)
        self.assertNotIn("yaw", json.dumps(report, allow_nan=False))
        self.assertEqual(report["cut_samples"], 6)
        self.assertEqual(len(report["models"]), 9)
        self.assertGreater(report["returns"], 0)
        for latency in (50_000, 200_000, 400_000):
            scores = {s["mode"]: s for s in report["models"] if s["assumed_ready_us"] == latency}
            self.assertEqual(set(scores), {"warm", "forecast", "combined"})
            warm, forecast = scores["warm"], scores["forecast"]
            self.assertEqual(warm["issued"], 0)
            self.assertIsNone(warm["precision"])
            self.assertGreater(warm["warm_hits"], 0)
            self.assertEqual(forecast["warm_hits"], 0)
            self.assertGreater(forecast["issued"], 0)
            if latency == 50_000:
                self.assertGreater(forecast["hits"], 0)
            for s in scores.values():
                self.assertEqual(s["issued"], s["hits"]+s["cancelled"]+s["late"]+s["unused_at_end"])
                self.assertEqual(report["added"], s["warm_hits"]+s["hits"]+s["fallback"])
                self.assertEqual(s["preparation_count"], s["issued"]+s["fallback"])
                self.assertLessEqual(s["peak_reserved_bytes"], (F.MAX_WARM+F.MAX_COLD)*F.RESERVE)
                self.assertLessEqual(s["warm_hits"], report["returns"])

    def test_reject_invalid_history(self):
        rows, _, _, _ = self.route
        initial = rows[0][4]
        for path, value in (
            ((0, 0, 4), [-1]), ((0, 0, 4), initial[::-1]), ((0, 1, 0), True),
            ((0, 1, 1), float("nan")), ((0, 1, 2), 20001), ((0, 1, 3), 181),
            ((0, 1, 4), [0]), ((0, 1, 4), [True]), ((0, 1, 4), [10202]), ((0, 1, 4), [-1]),
            ((0, 1, 4), [initial[0]]), ((0, 1, 4), [1, 1]), ((0, 1, 4), [-initial[0], initial[0]]),
            ((0, 1, 4), [1, 2, 3, 4, 5]), ((0, 1, 4), list(range(-193, 0))),
            ((0, 7, 3), 2.01), ((0, 360, 1), 6000), ((0, 362, 3), 180),
            ((1, "replaced"), 1), ((1, "peak"), 192), ((1, "unknown_bounds"), 1),
            ((1, "returns"), 0), ((1, "samples"), 1440), ((2, 0, "aligned"), 353),
            ((2, 1, "batches"), 0), ((2, 1, "exact"), -1), ((3, 0, "retained"), 0),
            ((3, 1, "tick"), 721), ((3, 2, "live"), 0)):
            trial = deepcopy(self.route)
            dest = trial
            for part in path[:-1]:
                dest = dest[part]
            dest[path[-1]] = value
            with self.subTest(path=path), self.assertRaises(ValueError):
                T.evaluate(*trial)
        with self.assertRaises(ValueError):
            T.evaluate(rows[:-1], *self.route[1:])

    def test_transient_absence_does_not_count_as_continuous(self):
        # Keep one permanent key. A second retires on the turn and comes
        # back before first alignment. Endpoint intersection would report two.
        rows, report, legs, cuts = deepcopy(self.route)
        for r in rows:
            r[4] = {0: [1, 10201], 361: [-1], 362: [1]}.get(r[0], [])
        report.update(initial=2, final=2, peak=2, distinct=2, added=1, removed=1, returns=1, exact=1,
                      valid_bounds=2*len(rows)-1)
        for i, leg in enumerate(legs):
            leg.update(batches=2, returns=int(i > 0), exact=int(i > 0))
        for i, cut in enumerate(cuts):
            cut.update(live=2, retained=1 if not i else 2)
        T.history(rows, report, legs, cuts)
        cuts[0]["retained"] = 2
        with self.assertRaises(ValueError):
            T.history(rows, report, legs, cuts)


if __name__ == "__main__":
    unittest.main()
