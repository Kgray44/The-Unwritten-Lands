"""Synthetic O11.9 fixtures. Run via python -B -m unittest from root."""
from dataclasses import replace
import unittest

from . import MeadowForecast as M
from . import WarmBytes as W
from Tools.Performance.Governor.Pressure import LocalPressure


def item(x=0, order=b"ABC"):
    return W.Payload(7, (x, -1), W.REVISIONS, order)


def tick(ledger, t, epoch=7, pressure="normal", cut=False):
    ledger.begin(M.Pose(t, 0, -1, 0, cut=cut, epoch=epoch), pressure)


class WarmBytesTests(unittest.TestCase):
    def test_48m_same_stock_decisions_and_bounded_reuse(self):
        runs = list(W.compare())
        self.assertEqual(len({r["key_trace"] for r in runs}), 1)
        self.assertEqual([r["warm_hits"] for r in runs], [81, 77, 9, 0])
        self.assertEqual([r["peak_slots"] for r in runs], [24, 24, 13, 0])
        for r in runs:
            self.assertEqual((r["added"], r["retired"]), (420, 408))
            self.assertEqual(r["added"], r["warm_hits"] + r["fallback"])
            self.assertEqual(r["retired"], sum(r[k] for k in
                ("refused", "expired", "evicted", "invalidated", "warm_hits", "remaining")))
            self.assertEqual(r["admitted_bytes"], r["remaining_bytes"] +
                             r["discarded_bytes"] + r["reused_bytes"])
            self.assertLessEqual(r["peak_bytes"], r["cap_bytes"])
        self.assertEqual(runs[0]["peak_bytes"], M.MAX_WARM * M.RESERVE)
        self.assertEqual({r["admitted_bytes"] for r in runs[:-1]}, {408 * M.RESERVE})
        self.assertEqual(runs[-1]["refused"], 408)

    def test_pairs_have_equal_total_and_vary_by_key(self):
        charges = set()
        for y in range(7):
            a = W.fixture(0, (0, y), True).size
            b = W.fixture(0, (0, -1-y), True).size
            self.assertEqual(a+b, 2*M.RESERVE)
            charges.update((a, b))
        self.assertEqual(charges, set(range(16384, 8*16384, 16384)))

    def test_match_includes_revisions_record_order_epoch_and_key(self):
        p = item()
        changes = [None, replace(p, epoch=8), item(1), item(order=b"BAC"), item(order=b"ABD")]
        for i in range(len(p.dependencies)):
            deps = list(p.dependencies)
            deps[i] += 1
            changes.append(replace(p, dependencies=tuple(deps)))
        for candidate in changes:
            w = W.Warm()
            tick(w, 0)
            w.retain(p)
            tick(w, 1)
            w.demand(p.key, candidate)
            self.assertEqual((w.reused, w.fallback, w.invalidated, w.used), (0, 1, 1, 0))
            self.assertEqual(w.discarded_bytes, p.size)

    def test_inclusive_ttl_and_cuts(self):
        p = item()
        for age, hits in ((M.TTL, 1), (M.TTL + 1, 0)):
            w = W.Warm()
            tick(w, 0)
            w.retain(p)
            tick(w, age, cut=True)
            w.demand(p.key, p)
            w.demand(p.key, p)
            self.assertEqual((w.reused, w.expired, w.fallback), (hits, 1-hits, 2-hits))
            self.assertEqual(w.used, 0)

    def test_world_change_and_time_regression(self):
        w = W.Warm()
        tick(w, 5)
        w.retain(item())
        tick(w, 6, epoch=8)
        w.retain(item())
        self.assertEqual((w.invalidated, w.refused, w.used), (1, 1, 0))
        for t, epoch in ((6, 8), (4, 8), (7, 7)):
            with self.assertRaises(ValueError):
                tick(w, t, epoch)

    def test_fifo_exact_byte_fit_and_oversized_denial(self):
        w = W.Warm(cap=6*W.RECORD)
        tick(w, 0)
        w.retain(item(1))
        w.retain(item(2))
        w.retain(item(3, b"0123456"))
        self.assertEqual((w.used, w.refused, w.evicted), (w.cap, 1, 0))
        w.retain(item(4, b"A"))
        self.assertEqual(tuple(w.pool), ((2, -1), (4, -1)))
        w.retain(item(5, b"abcdef"))
        self.assertEqual((w.used, w.evicted, tuple(w.pool)), (w.cap, 3, ((5, -1),)))
        self.assertEqual(w.discarded_bytes, 7*W.RECORD)

    def test_slot_cap_and_no_duplicate_retirement(self):
        w = W.Warm()
        tick(w, 0)
        for i in range(M.MAX_WARM + 1):
            w.retain(item(i))
        self.assertEqual((w.peak_slots, w.evicted), (M.MAX_WARM, 1))
        self.assertNotIn(item().key, w.pool)
        with self.assertRaises(ValueError):
            w.retain(item(1))

    def test_pressure_and_missing_never_consume_stock_demand(self):
        for usage in (75, 90, None):
            policy = LocalPressure()
            w = W.Warm()
            tick(w, 0, pressure=policy.sample(0, 50, 100))
            w.retain(item())
            tick(w, 1, pressure=policy.sample(1, usage, 100))
            w.retain(item(2))
            w.demand(item().key, item())
            self.assertEqual((w.invalidated, w.refused, w.fallback, w.used), (1, 1, 1, 0))

    def test_empty_disabled_and_malformed(self):
        for cap in (True, -1, W.CAP+1):
            with self.assertRaises(ValueError):
                W.Warm(cap)
        for change in (dict(ordered=bytearray(b"ABC")), dict(ordered=bytes(1025)),
                       dict(key=(True, -1)), dict(epoch=-1), dict(dependencies=()),
                       dict(dependencies=list(W.REVISIONS)), dict(dependencies=(0,)*6)):
            with self.assertRaises(ValueError):
                replace(item(), **change)
        for cap, p in ((0, item()), (W.CAP, None), (W.CAP, item(order=b""))):
            w = W.Warm(cap)
            tick(w, 0)
            w.retain(p)
            self.assertEqual((w.used, w.refused), (0, 1))


if __name__ == "__main__":
    unittest.main()
