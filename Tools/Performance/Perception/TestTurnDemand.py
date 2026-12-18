"""Exercise the actual receipt and callback on a fully synthetic stock schedule."""
from copy import deepcopy
from hashlib import sha256
from importlib.util import module_from_spec, spec_from_file_location
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from unittest.mock import patch
import json
from math import cos, pi, sin
import unittest

from . import DemandForecast as D, MeadowForecast as F, MeadowReplay as M
from . import MeadowEdgePatch as P, TurnEdge as E, TestTurnReceipt as ReceiptMock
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


class Edge(unittest.TestCase):
    def test_threshold_crossings(self):
        start = F.Pose(0,-320,600,0)
        live = set(F.desired(start,4800))
        key = (4,0)
        self.assertNotIn(key,live)
        self.assertIn(key,E.watch(start,live))
        for x,due in ((-301,False),(-300,True),(-250,True)):
            actual = E.test_skip(start,F.Pose(1,x,600,0),live)
            self.assertEqual(key in actual[1],due)
        for x,angle in ((-220,0),(-320,.09),(-320,pi)):
            self.assertIsNone(E.test_skip(start,F.Pose(1,x,600,angle),live))
        self.assertIsNone(E.test_skip(start,start,set()))

    def test_signed_moves_and_look(self):
        for i in range(120):
            a = F.Pose(0,-1200*i+.1,i*123-5600,.057*i)
            b = F.Pose(1,a.x-70,a.y+70,a.yaw+.089)
            for radius in (2000,3900,4800,6200):
                live = set(F.desired(a,radius))
                self.assertLessEqual(set(F.desired(b,radius))-live,E.watch(a,live,radius))

    def test_live_bare_key_and_missing_history(self):
        samples = [[t,-320 if t<2 else -260,600,0,[]] for t in range(4)]
        key = (4,0)
        before = F.desired(E.pose_at(samples,0),4800)
        trial = [(0,0,[],[]),(1,1,[],[(encode(k),0) for k in before]),(3,0,[],[])]
        result = E.review(samples,trial,{3:{key}})
        self.assertEqual(result["late_skips"][0]["eligible_min"],1)
        trial[1][3].append((encode(key),0))
        with self.assertRaises(ValueError):
            E.review(samples,trial,{3:{key}})
        result = E.review(samples,[(2,0,[],[])],{2:{key}})
        self.assertEqual((result["unresolved"],result["unresolved_late"]),(1,1))

    def test_changed_schedule_preserves_budget(self):
        for cost in ((50,300,120),(50,800,120)):
            baseline = E.simulate(sprint(),cost,edge=False)
            changed = E.simulate(sprint(),cost,edge=True)
            self.assertLess(changed["missing_tile_updates"],baseline["missing_tile_updates"])
            self.assertGreater(changed["scans"],baseline["scans"])
            self.assertGreater(changed["missing_updates"],0)
            self.assertEqual(changed["overflows"],0)
            self.assertLessEqual(changed["peak_live"],F.MAX_LIVE)
        with self.assertRaises(ValueError):
            E.simulate([F.Pose(t,0,0,0) for t in (0,3,2)],cost,edge=True)

    def test_stock_cannot_claim_edge(self):
        rows,visible = native()
        text = joined(rows,demand=lambda i:visible[min(i//6,240)])
        events,samples,_ = R.session(text,7,True,True,True,False,True)
        with self.assertRaises(ValueError):
            W.analyze(rows,2.,samples,events[5]["populations_sha256"],events[5],1,demand=True,edge=True)


class Trial(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        temp = TemporaryDirectory()
        cls.addClassCleanup(temp.cleanup)
        root = cls.root = Path(temp.name)
        for name,pin in P.PINS.items():
            path = root/name
            path.parent.mkdir(parents=True,exist_ok=True)
            if name in (P.PER+"MeadowEdge.h",P.TOOLS+"TurnEdge.py",P.TOOLS+"TurnDemand.py",P.TOOLS+"TurnWork.py"):
                data = P.checked(P.ROOT/name,pin).encode()
            else:
                data = subprocess.check_output(["git","--no-lazy-fetch","--no-replace-objects","cat-file","blob",pin],
                                               cwd=P.ROOT,timeout=10)
            path.write_bytes(data)
        cls.diff = P.patch(root)
        for name,modify in ((P.SRC+"Meadow.cpp",P.meadow),(P.TOOLS+"TurnSurvey.py",P.survey),
                            (P.TOOLS+"TurnReceipt.py",P.receipt)):
            path = root/name
            path.write_bytes(modify(path.read_text(encoding="utf8")).encode())
        def module(name):
            spec = spec_from_file_location(__package__+"."+name,root/P.TOOLS/(name+".py"))
            mod = module_from_spec(spec)
            spec.loader.exec_module(mod)
            return mod
        cls.survey,cls.receipt = module("TurnSurvey"),module("TurnReceipt")
        cls.receipt.T = cls.survey

    def test_anchors_and_rollback(self):
        self.assertEqual(self.diff.count("+++ b/"),3)
        self.assertEqual(sha256((self.root/P.SRC/"Meadow.cpp").read_bytes()).hexdigest(),
                         "dbd345741fae7acc91c4f6ec19169bf19dd2c634533cc69db5d8544374adb800")
        with self.assertRaises(ValueError):
            P.patch(self.root)

    def test_flag_requires_separate_core_demand(self):
        base = ReceiptMock.CMD+" -TurnLens -TurnTrack -TurnWork -TurnEdge"
        for suffix in (""," -TurnDemand -MeadowStock"," -TurnDemand -MeadowReuse"," -TurnDemand -TurnProof"):
            with self.assertRaises(ValueError):
                self.survey.settings(base+suffix)
        self.assertFalse(self.survey.authorized(base+" -TurnDemand",ReceiptMock.ENV,ReceiptMock.ROOT,ReceiptMock.RECORD,
                                               ReceiptMock.RECORD["child"],ReceiptMock.RECORD["pid"],22.))

    def test_trial_callback_and_native_oracle(self):
        opened = ReceiptMock.RECORD | dict(owner="core",job="o11-integration")
        closed = DONE | dict(owner="core",job="o11-integration")
        command = ReceiptMock.CMD.replace(T.__file__,self.survey.__file__)+" -TurnEdge"
        env = ReceiptMock.ENV.copy()
        env["UNWRITTEN_REVIEW_YIELD"] = str(ReceiptMock.ROOT/"Evidence"/"window-core-101.yield")
        rows,visible = native(edge=True)
        with patch.multiple(ReceiptMock,T=self.survey,RECORD=opened,CMD=command,ENV=env):
            text = joined(rows,demand=lambda i:visible[min(i//6,240)])
        # Core requires the native frame suffix on each work record.
        frames = iter(rows)
        def frame(line):
            if "GENESIS_TURN_WORK " not in line:
                return line
            number = next(frames)[1]["frame"]%1000
            return line.replace(ReceiptMock.PREFIX,ReceiptMock.PREFIX.rsplit("[",1)[0]+f"[{number:3d}]",1)
        text = "\n".join(map(frame,text.splitlines()))+"\n"
        def parse(data,window=closed):
            return self.receipt.parse(data,window,REV,lens=True,track=True,work=True,demand=True)
        report = parse(text)["demand"]
        self.assertGreater(report["edge_trial"]["triggers"],0)
        self.assertNotIn("edge_shadow",report)
        for altered in (text.replace(" -TurnEdge",""),text.replace('"edge": true','"edge": false')):
            with self.assertRaises(ValueError):
                parse(altered)
        with self.assertRaises(ValueError):
            parse(text,DONE)


if __name__ == "__main__":
    unittest.main()
