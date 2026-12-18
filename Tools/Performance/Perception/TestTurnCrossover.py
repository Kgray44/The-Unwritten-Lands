"""Synthetic comparisons. No windows are acquired or fabricated for use as evidence."""
import unittest
from unittest.mock import patch

from . import TurnCrossover as X


def path(entries):
    return [[t,0.,0.,0.,entries.get(t,[])] for t in range(1441)]


def site_log():
    prefix = "[2026.12.18-06.00.00:000][  2]LogTemp: Display: GENESIS_"
    lines = ["STONES count=3000 vertices=74 tiles=1810 radius_cm=490.1",
             "GROVE SM_BoulderFit count=3000 placement_ms=4.70 register_ms=16.92",
             "ISLAND digest=84a44bd3 vertices=66049 sample_ms=60.52 collision_ms=48.67 total_ms=199.03"]
    text = "LogPlayLevel: Creating play world package:\n"+"\n".join(prefix+s for s in lines)
    return text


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

    def test_bed_sites_require_both_arms_and_all_seven_windows(self):
        series = (
            (404,410,410,0,(-4,3),4328.74),
            (452,458,458,-2,(-1,0),3720.74),
            (500,506,506,-1,(-4,3),3112.74),
            (512,518,518,-2,(-3,2),2960.74),
            (1310,1316,1316,-2,(-4,3),1972.74),
            (1358,1364,1364,-4,(-1,0),1364.74),
            (1382,1388,1388,-4,(-2,1),1060.74),
        )
        def arm(delay):
            samples = path({})
            rows = []
            for t,_,end,x,ys,near in series:
                rows.extend([(t-6,1,[],[]),(t,int(delay==0),[],[])])
                samples[t+delay][4] = [(x+50)*101+y+51 for y in ys]
                for tick in range(t,end):
                    samples[tick][1] = near+end-1-tick if tick!=end-1 else near
            return dict(samples=samples,rows=rows)
        runs = [arm(i) for i in (0,6,6,0)]
        result = dict(arrivals=X.envelope([r["samples"] for r in runs]),bed_trial={})
        def check():
            with patch.object(X.C,"schedule",side_effect=lambda r:r["rows"]):
                return X.sites([("work",site_log(),{})]*4, "c633a31ec1285e87223a91ab3f6625dbb38d03f5", runs, result)
        self.assertTrue(all(w["both_bed_skipped_opening_scan"] for w in check()))
        result["bed_trial"] = None
        with self.assertRaises(ValueError):
            check()
        result["bed_trial"] = {}
        result["arrivals"]["arrivals"]["later"] = 12
        with self.assertRaises(ValueError):
            check()
        result["arrivals"]["arrivals"]["later"] = 14
        runs[2]["samples"][504][1] = 3112.73
        with self.assertRaises(ValueError):
            check()

    def test_delayed_site_fixture_requires_whole_intervals(self):
        keys = lambda x,*ys: [(x+50)*101+y+51 for y in ys]
        a = keys(-3,-3,2)
        b = keys(-1,-5,4)
        def run(first,second):
            samples = path({first:a,second:b})
            for start,end,x in ((608,614,1744.74),(656,668,1060.74)):
                for t in range(start,end):
                    samples[t][1] = x+(end-1-t)
            return dict(samples=samples,rows=[(t,int(t not in (608,656) or first==608),[],[])
                                               for t in (602,608,650,656)])
        runs = [run(608,656),run(614,662),run(614,668),run(608,656)]
        text = site_log()
        result = dict(arrivals=X.envelope([r["samples"] for r in runs]))
        def check(log=text):
            with patch.object(X.C,"schedule",side_effect=lambda r:r["rows"]):
                return X.sites([("work",log,{})]*4,"68ec9032cb32685830eb9f28c6a9789324673c37",runs,result)
        self.assertEqual([w["checked_ticks"] for w in check()],[6,12])
        for bad in (text.replace("490.1","490.2"),text+"\n"+text.splitlines()[1]):
            with self.assertRaises(ValueError):
                check(bad)
        # A closer sample on the second reuse arm after the first arrived.
        runs[2]["samples"][663][1]=1059.
        with self.assertRaises(ValueError):
            check()
        runs[2]["samples"][663][1]=1064.74
        runs[1]["rows"][1]=(608,1,[],[])
        with self.assertRaises(ValueError):
            check()

    def test_no_pairing_disjoint_visits(self):
        a = path({0:[1,2],3:[3],5:[-3]})
        b = path({0:[2],1:[1],5:[3]})
        c = path({0:[1],3:[3]})
        self.assertEqual(X.envelope([a,b,c,a])["unpaired_keys"],3)

    def test_placement_from_independent_cumulative_counts(self):
        def row(seq,counts):
            return dict(seq=seq,game=seq/10,added=[
                (k,n,0,0,0,10*k) for k,n in enumerate(counts,1)])
        rows = [row(1,[10,10,20,0]),row(2,[10,10,20,0]),row(3,[10,10])]
        stock = dict(start=.1,storage="stock",native=rows,cache_reports=None)
        reports = {1:(0,0),2:(1,20),3:(2,30)}
        reuse = stock | dict(storage="reuse",cache_reports=reports)
        groups = X.placement(stock,reuse)
        self.assertEqual(groups["hit"]["plants"],20)
        self.assertEqual(groups["regenerated"]["batches"],2)
        self.assertEqual(groups["bare"]["batches"],1)
        # Both 10-plant returns could be the second hit. Neither gets credit.
        self.assertEqual(groups["ambiguous"]["batches"],2)
        self.assertEqual(groups["ambiguous"]["stock"]["median_ns"],15.)
        self.assertEqual(groups["hit"]["lower_in_reuse_run"],0)
        self.assertIsNone(X.placement(stock | dict(native=rows[:-1]),reuse))
        for bad in ((1,19),(3,40),(0,20),(5,40)):
            with self.assertRaises(ValueError):
                X.visits(reuse | dict(cache_reports=reports | {2:bad}))

    def test_new_visits_and_equal_subset_totals(self):
        rows = [dict(seq=i,game=i/10,added=[
                    (k,n,0,0,0,0) for k,n in enumerate([1,2,3,4],1)]) for i in (2,3)]
        groups = X.visits(dict(start=.1,storage="reuse",native=rows,
                               cache_reports={2:(0,0),3:(2,5)}))
        self.assertEqual([row[2] for row in groups.values()],["first"]*4+["ambiguous"]*4)

    def test_bed_strata_and_leg_boundaries(self):
        a = {(100,0):(8,500,"first",360),(101,1):(1,100,"regenerated",450),
             (102,0):(2,10,"first",520),(103,0):(3,200,"first",720)}
        b = a | {(100,0):(8,90,"first",361),(102,0):(2,8,"first",514),
                 (103,0):(4,50,"first",720)}
        checks = {100:90,101:0,102:8,103:11}
        result = X.bed_groups(a,b,checks)
        self.assertEqual((result["unmatched_stock"],result["unmatched_bed"]),(2,2))
        self.assertEqual(result["fine"]["all"],dict(visits=1,plants=2,stock_ns=10,bed_ns=8,lower_with_bed=1))
        self.assertEqual(result["fine"]["same_tick"]["visits"],0)
        self.assertEqual(result["control"]["same_tick"]["visits"],1)
        with self.assertRaises(ValueError):
            X.bed_groups(a,b,{})
        with self.assertRaises(ValueError):
            X.bed_groups(a,b | {(101,1):(1,10,"hit",450)},checks)

    def test_bed_arms_must_match(self):
        for modes in (("stock","bed","reuse","stock"),("stock","implicit","implicit","stock")):
            with self.assertRaises(ValueError):
                X.evaluate([dict(storage=s) for s in modes])
        run = dict(storage="bed",arm="work",controls=[],local_bed=False)
        with self.assertRaises(ValueError):
            X.C.compare(run,run | dict(storage="stock"),"core")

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
