"""Exercise the actual receipt and callback on a fully synthetic stock schedule."""
from copy import deepcopy
import json
from math import cos, pi, sin
import unittest

from . import DemandForecast as D, MeadowForecast as F, MeadowReplay as M
from . import TurnReceipt as R, TurnSurvey as T, TurnWork as W
from .TestTurnForecast import encode
from .TestTurnReceipt import CMD, DONE, REV
from .TestTurnWork import joined


def sprint():
    for i in range(241):
        turn = max(i-1,0)//60 % 2
        x = 76*min(i % 120,120-i % 120)+(325 if turn else -325)
        yield F.Pose(i*100_000, x, 0, pi*turn)


def breaks():
    """Variable cadence, curved traversal with repeated cuts and turn-around."""
    t = 0
    for i in range(241):
        if i:
            t += (65_000,110_000,130_000,95_000)[(i-1)%4]
        x = min(i,240-i)*54
        y = 480*sin(i*.07)
        yaw = .34*sin(i*.12)+(pi if (i//5)%2 and 64<=i<104 or i>=121 else 0.)
        yield F.Pose(t,x,y,yaw,i in (121,180))


def stock_frames(poses, costs=M.COSTS, radius=4800):
    poses = iter(poses)
    now = next(poses)
    stock = F.Stock(now,radius,costs)
    frames = [D.Update(now,now.t,frozenset(stock.live),(),())]
    for now in poses:
        change = stock.tick(now)
        frames.append(D.Update(now,now.t+change.elapsed,frozenset(stock.live),change.waiting,
                               tuple((k,1) for k in change.added)))
    return frames


def native(edge=False):
    # Only two keys are populated. All bare attempts and removals must
    # reconcile with the same HISM witness and the full pending suffix.
    poses = iter(sprint())
    opening = next(poses)
    stock = F.Stock(opening,4800,M.COSTS)
    initial = F.desired(opening,4800)
    crops = {(0,0),(-1,0)}
    rows, visible = [], []
    for i in range(260):
        tick = (i+1)*6
        t = tick-120
        if t <= 0:
            pose = opening
            change = F.Delta(tuple(initial[4*i:4*i+4]), (), tuple(initial[4*i+4:]),
                             1250 if 4*i < len(initial) else 0)
            live = min(4*i+4,len(initial))
        else:
            pose = next(poses)
            # Independent oracle. No watcher or envelope in the producer.
            if edge and set(F.desired(pose,4800))-stock.live:
                stock.settled = False
            change = stock.tick(pose)
            live = len(stock.live)
        if t >= 0:
            visible.append((-1,0) in stock.live)
        wall = 10**9+tick*100_000//6
        data = dict(eye=[pose.x,pose.y], look=[cos(pose.yaw),sin(pose.yaw)],
                    waiting=list(map(encode,change.waiting)),issue_us=wall+change.elapsed+2)
        added = [[encode(k),int(k in crops),144,13824,128 if k in crops else 0,50000]
                 for k in change.added]
        row = dict(seq=i+1, frame=5000+tick, game=round(tick/60,7), wall_us=wall,
                   stride=96,instance=128,scan=int(change.elapsed>0),live=live,
                   destroyed=len(crops.intersection(change.retired)),update=change.elapsed*1000,
                   retire=50000*len(change.retired),place=50000*len(added),setup=0,reg=0,submit=0,
                   added=added,removed=list(map(encode,change.retired)),demand=data)
        rows.append((0 if t <= 0 else (t-1)//360+1,row))
    return rows, visible


class Demand(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rows, visible = native()
        cls.text = joined(cls.rows,demand=lambda i: visible[min(i//6,240)])
        events, cls.samples, _ = R.session(cls.text,7,True,True,True,False,True)
        cls.census = events[5]

    def test_native_coverage(self):
        result = R.parse(self.text,DONE,REV,lens=True,track=True,work=True,demand=True)
        report = result["demand"]
        self.assertNotIn("work", result)
        self.assertIsNone(result["pre_submission_equality"])
        self.assertEqual((report["updates"],report["arrivals"],report["populated"]),(240,168,2))
        self.assertEqual(report["same_tick_camera"],240)
        self.assertEqual(report["edge_shadow"],dict(stock_skip_gates=115,triggers=28,
                                                    eligible_tile_updates=68,peak_watch=4,overflow_skips=0))
        self.assertEqual((report["peak_waiting"], report["pending_then_added"],report["pending_still_waiting"]),
                         (8,26,12))
        self.assertNotIn('"eye"', json.dumps(report,allow_nan=False))
        for row in report["models"]:
            self.assertLessEqual(row["populated_hits"], 2)
            self.assertEqual(row["populated_hits"]+row["bare_hits"],row["hits"])

    def test_controls(self):
        for extra in ("", " -TurnLens -TurnTrack", " -TurnLens -TurnTrack -TurnWork -TurnProof"):
            with self.assertRaises(ValueError):
                T.settings(CMD+extra+" -TurnDemand")
        for work,proof,demand in ((True,True,True),(False,False,True),(True,False,False)):
            with self.assertRaises(ValueError):
                R.parse(self.text,DONE,REV,False,True,True,work,proof,demand)

    def test_bad_timeline_or_queue(self):
        waiting = self.rows[0][1]["demand"]["waiting"]
        for i,key,value in ((0,"waiting",waiting[1:]),(0,"waiting",waiting[::-1]),
                            (0,"waiting",waiting+[waiting[0]]),(0,"waiting",[True]),(20,"eye",[0,0]),
                            (1,"look",[0,0]),(0,"issue_us",1),(0,"issue_us",10**9+200001),
                            (30,"look",[float("nan"),1]),(30,"extra",True)):
            rows = deepcopy(self.rows)
            rows[i][1]["demand"][key] = value
            with self.subTest(key=key,i=i), self.assertRaises(ValueError):
                W.analyze(rows,2.,self.samples,self.census["populations_sha256"],self.census,1,demand=True)

    def test_deadlines_and_backpressure(self):
        for poses in (sprint(), M.pan(), M.b05()):
            frames = stock_frames(poses)
            saved = deepcopy(frames)
            sweep = D.compare(frames)
            self.assertEqual(saved,frames)
            for model in sweep["models"]:
                self.assertLessEqual(model["peak_reserved_bytes"],D.CAP)
                self.assertEqual(model["issued"],model["hits"]+model["late"]+model["unused"]+model["cancelled"])
                self.assertEqual(model["starts"],sweep["arrivals"]+model["wasted"])
                self.assertEqual(model["fallback"]+model["hits"],sweep["arrivals"])
                self.assertLessEqual(model["waiting_hits"],model["from_waiting"])
        for r in D.compare(stock_frames(sprint()),cap=0)["models"]:
            self.assertEqual(r["issued"],0)
            self.assertIsNone(r["precision"])

    def test_independent_changing_cadence(self):
        frames = stock_frames(breaks(),(50,700,300))
        for cap, result in ((D.CAP,(62,59)),(D.CAP//2,(74,27))):
            report = D.compare(frames,cap=cap)
            self.assertEqual((report["arrivals"],report["pending_then_dropped"]),(211,27))
            for model in report["models"]:
                self.assertLessEqual(model["peak_reserved_bytes"],cap)
                if model["policy"] == "selective" and model["assumed_ready_us"] == 50_000:
                    self.assertEqual((model["hits"],model["wasted"]),result)

    def test_fixed_sprint_and_variable_deadlines(self):
        result = D.compare(stock_frames(sprint()))
        selective = [m for m in result["models"] if m["policy"] == "selective"]
        self.assertEqual([m["hits"] for m in selective],[138,116,92])
        self.assertEqual([m["starts"] for m in selective],[180,180,180])
        for delay in (49_999,50_000,50_001):
            model = D.Replay("waiting",50_000,D.CAP)
            key = (1,0)
            model.step(D.Update(F.Pose(1,0,0,0),1501,frozenset(),(key,),()),
                       ({},{}),[100_000,100_000],100_000)
            pose = F.Pose(1501+delay,0,0,0)
            model.step(D.Update(pose,pose.t,frozenset({key}),(),((key,0),)),
                       ({},{}),[100_000,100_000],delay)
            self.assertEqual((model.hits,model.late),(int(delay >= 50_000),int(delay < 50_000)))
            self.assertEqual(model.populated_hits,0)

    def test_cancellation_and_epoch(self):
        a = F.Pose(0,0,0,0)
        b = F.Pose(100_000,0,0,0,epoch=1)
        self.assertIsNone(D.candidate_sets(a,b,4800,[100_000],0))
        model = D.Replay("waiting",200_000,D.CAP)
        key = (2,3)
        model.step(D.Update(a,0,frozenset(),(key,),()), ({},{}), [250_000,250_000], 250_000)
        self.assertIn(key,model.jobs)
        model.step(D.Update(b,100_000,frozenset(),(),()),None, [],100_000)
        self.assertTrue(model.jobs[key].cancelled)
        model.step(D.Update(F.Pose(200_000,0,0,0),200_000,frozenset({key}),(),((key,1),)),None, [],100_000)
        self.assertFalse(model.jobs)
        self.assertEqual((model.hits, model.cancelled),(0,1))


if __name__ == "__main__":
    unittest.main()
