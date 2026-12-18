"""Synthetic comparisons. No windows are acquired or fabricated for use as evidence."""
import unittest
from unittest.mock import patch

from . import TurnCrossover as X


def path(entries):
    return [[t,0.,0.,0.,entries.get(t,[])] for t in range(1441)]


class Crossover(unittest.TestCase):
    def test_arrival_ranges(self):
        a = path({0:[1],5:[2,3,4,5],12:[-1],20:[1]})
        b = path({0:[1],4:[2,5],5:[4],7:[3],12:[-1],20:[1]})
        c = path({0:[1],3:[2],5:[4],6:[5],8:[3],12:[-1],20:[1]})
        result = X.envelope([a,b,c,a],{3:18})
        self.assertEqual(result["opening"],1)
        self.assertEqual(result["unpaired_keys"],0)
        self.assertEqual(result["arrivals"],dict(earlier=1,later=1,inside=2,mixed=1))
        review, = result["late_windows"]
        self.assertEqual([review[k] for k in ("last_stock","first_reuse","last_reuse","inspect_tick","plants")],
                         [5,7,8,6,18])

    def test_no_pairing_disjoint_visits(self):
        a = path({0:[1,2],3:[3],5:[-3]})
        b = path({0:[2],1:[1],5:[3]})
        c = path({0:[1],3:[3]})
        self.assertEqual(X.envelope([a,b,c,a])["unpaired_keys"],3)

    def test_nominal_rectangle(self):
        self.assertEqual(X.footprint([1,-100,600,180,[]],5101),(100.,180.))
        self.assertEqual(X.footprint([1,600,600,0,[]],5101),(0.,None))
        self.assertEqual(X.footprint([1,-300,-400,0,[]],5101)[0],500.)

    def test_no_shared_process_overlap_or_role_mix(self):
        records = [dict(owner="core",job="o11-integration",child=20+i,started=2*i,finished=2*i+1)
                   for i in range(4)]
        with patch.object(X.C.R,"released") as released:
            X.check_windows(records,"dummy")
            self.assertEqual(released.call_count,4)
            for change in (dict(child=20),dict(owner="optimization"),dict(job="other"),dict(started=4)):
                with self.assertRaises(ValueError):
                    X.check_windows(records[:3]+[records[3]|change],"dummy")
            with self.assertRaises(ValueError):
                X.check_windows(records[::-1],"dummy")

    def test_no_swapped_arms_or_implicit_baseline(self):
        for controls in (("stock","reuse","stock","reuse"),("implicit","reuse","reuse","stock")):
            with self.assertRaises(ValueError):
                X.evaluate([dict(storage=s) for s in controls])


if __name__ == "__main__":
    unittest.main()
