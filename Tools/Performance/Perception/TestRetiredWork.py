"""Synthetic capacity and event checks. No engine measurements or transform equality."""
from copy import deepcopy
import json
from math import pi
import unittest

from . import MeadowForecast as F, RetiredWork as W

K = 1024
A = (1, 30, 512*K, 9300)
B = (2, 50, 256*K, 7100)
C = (3, 40, 512*K, 5900)


def row(tick, us, removed=(), added=()):
    return dict(tick=tick, elapsed_us=us, removed=removed, added=added, private="redacted")


def warmup(n):
    return [row(i*6+1, i*100_000, added=tuple((k, 1, 144*96, 999)
                for k in range(i*4+1, min(n, (i+1)*4)+1))) for i in range((n+3)//4)]


def sprint():
    """A 10 Hz stock example with illustrative populations, slack and placement costs."""
    stock = F.Stock(F.Pose(0, -325, 0, 0), 4800, (50, 300, 120))

    def code(key):
        return 1+(key[0]+50)*101+(key[1]+50)

    def arrival(key):
        k = code(key)
        n = k % 139 if k % 11 else 0
        return k, n, (144+48*(k % 3))*96, 20000+n*500

    initial = sorted(stock.live)
    rows = [row(1+i*6, i*100_000, added=tuple(map(arrival, initial[4*i:4*i+4])))
            for i in range((len(initial)+3)//4)]
    for i in range(1, 241):
        turn = (i-1)//60 % 2
        x = 76*min(i % 120, 120-i % 120)+(325 if turn else -325)
        delta = stock.tick(F.Pose(i*100_000, x, 0, pi*turn))
        rows.append(row(120+6*i, 2_000_000+i*100_000, tuple(map(code, delta.retired)),
                        tuple(map(arrival, delta.added))))
    return rows


class Retention(unittest.TestCase):
    def test_charge_active_and_retired_together(self):
        rows = [row(1, 0, added=(A,B)), row(7, 20, (1,), (C,)), row(13, 30, (3,), (A,))]
        result = W.replay(rows, 6)
        self.assertEqual(result["populated_arrivals"], 2)
        self.assertEqual(result["populated_placement_ns"], 15200)
        self.assertEqual(result["peak_required_active_bytes"], 768*K)
        full, half, off = result["models"]
        self.assertEqual(full["peak_combined_bytes"], 1280*K)
        self.assertEqual(full["peak_active_bytes"], 768*K)
        self.assertEqual(full["peak_retired_bytes"], 1024*K)
        self.assertEqual(full["candidate_placement_ns"], 9300)
        self.assertEqual(half["evicted_for_budget"], 2)
        self.assertEqual(half["evicted_bytes"], 1024*K)
        self.assertEqual(half["candidate_hits"], 0)
        self.assertEqual(off["refused"], 2)
        self.assertEqual(off["peak_combined_bytes"], 0)

    def test_refused_generation_cannot_be_recovered_on_retirement(self):
        rows = [row(1, 0, added=(A,C)), row(7, 10, (1,3), (C,A))]
        full, half, _ = W.replay(rows, 6)["models"]
        self.assertEqual(full["candidate_hits"], 2)
        self.assertEqual(half["opening_preserved"], 1)
        self.assertEqual(half["candidate_hits"], 0)  # C displaces retired A, active C cannot be displaced
        self.assertEqual(half["refused"], 1)
        self.assertEqual(half["final_active_bytes"], 512*K)

    def test_expiry_uses_wall_time_and_removal_order(self):
        rows = [row(1, 0, added=(A,B,C)), row(7, 100, (2,1,3), (C,)),
                row(13, 100+W.TTL, added=(A,)), row(19, 101+W.TTL, added=(B,))]
        full = W.replay(rows, 6)["models"][0]
        self.assertEqual(full["candidate_hits"], 2)
        self.assertEqual(full["candidate_placement_ns"], C[3]+A[3])
        self.assertEqual(full["expired"], 1)
        self.assertEqual(full["expired_bytes"], B[2])

    def test_shrink_change_and_bare(self):
        # Bare allocations can have positive capacity but are never retained.
        rows = [row(1, 0, added=(A,B,C,(4,0,144*96,8))),
                row(7, 1, (1,2,3,4), ((1,30,128*K,11), (2,49,256*K,12), (3,0,144*96,13), (4,0,144*96,8))),
                row(13, 2, (1,), ((1,30,128*K,17),))]
        result = W.replay(rows, 6)
        full = result["models"][0]
        self.assertEqual(result["shape_changes"], 3)
        self.assertEqual(result["bare_arrivals"], 2)
        self.assertEqual(full["mismatched"], 3)
        self.assertEqual(full["candidate_placement_ns"], 17)
        self.assertEqual(full["final_active_bytes"], 384*K)
        self.assertEqual(full["final_retired_bytes"], 0)

    def test_slot_pressure_and_unfit_payload(self):
        rows = warmup(25)
        rows += [row(49, 700000, tuple(range(25, 0, -1)), ((1,1,144*96,10), (25,1,144*96,20)))]
        full = W.replay(rows, 42)["models"][0]
        self.assertEqual(full["peak_retired"], 24)
        self.assertEqual(full["evicted_for_slots"], 1)
        self.assertEqual(full["candidate_placement_ns"], 10)
        rows = [row(1, 0, added=(A,B)), row(7, 10, (1,), ((3,30,1024*K,10), A))]
        half = W.replay(rows, 6)["models"][1]
        self.assertEqual(half["refused"], 1)
        self.assertEqual(half["evicted_for_budget"], 0)
        self.assertEqual(half["candidate_hits"], 1)

    def test_reject_invalid_sequences(self):
        first = row(1, 0, added=(A,))
        for trouble in (row(1, 0), row(1447, 1), row(7, -1), row(7, 1, (2,)), row(7, 1, (1,1)),
                        row(7, 1, added=(A,)), row(7, 1, added=(B,B)), row(7, 1, (True,)),
                        row(7, 1, added=(B,)*5), row(7, 1, added=((0,1,20,1),)),
                        row(7, 1, added=((2,1441,4000,1),)), row(7, 1, added=((2,1,0,0),)),
                        row(7, 1, added=((2,1,96,-1),)), row(7, 1, added=((2,1,2**20+1,1),))):
            with self.assertRaises(ValueError):
                W.replay([first, trouble], 6)
        for rows in ([row(1, 1), row(7, 2)], [first, row(6, 2, (1,)), row(7, 3)],
                     [first, row(7, 4), row(8, 3)], [first], [], [first]*321,
                     warmup(176)+[row(265, 5000000, added=((177,0,0,0),))]):
            with self.assertRaises(ValueError):
                W.replay(rows, 6)

    def test_synthetic_sprint(self):
        rows = sprint()
        before = deepcopy(rows)
        result = W.replay(rows, 120)
        self.assertEqual(rows, before)
        self.assertNotIn("redacted", json.dumps(result, allow_nan=False))
        self.assertEqual(result["measured_updates"], 240)
        self.assertGreater(result["populated_returns"], 0)
        full, half, off = result["models"]
        self.assertGreater(full["candidate_hits"], 0)
        self.assertGreater(half["refused"], 0)
        self.assertEqual(off["fallback"], result["populated_arrivals"])
        for model in result["models"]:
            self.assertLessEqual(model["candidate_hits"], result["populated_returns"])
            self.assertLessEqual(model["peak_combined_bytes"], model["budget_bytes"])
            self.assertLessEqual(model["candidate_placement_ns"], result["populated_placement_ns"])


if __name__ == "__main__":
    unittest.main()
