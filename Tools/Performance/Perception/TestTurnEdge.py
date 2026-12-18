"""No Unreal launches. Test both source proposals on temporary inputs only."""
from hashlib import sha256
from importlib.util import module_from_spec, spec_from_file_location
from math import pi
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from . import MeadowEdgePatch as P, TurnEdge as E, MeadowForecast as F
from . import TestTurnDemand as D, TestTurnReceipt as R
from .TestTurnForecast import encode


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
            baseline = E.simulate(D.sprint(),cost,edge=False)
            changed = E.simulate(D.sprint(),cost,edge=True)
            self.assertLess(changed["missing_tile_updates"],baseline["missing_tile_updates"])
            self.assertGreater(changed["scans"],baseline["scans"])
            self.assertGreater(changed["missing_updates"],0)
            self.assertEqual(changed["overflows"],0)
            self.assertLessEqual(changed["peak_live"],F.MAX_LIVE)
        with self.assertRaises(ValueError):
            E.simulate([F.Pose(t,0,0,0) for t in (0,3,2)],cost,edge=True)

    def test_stock_cannot_claim_edge(self):
        rows,visible = D.native()
        text = D.joined(rows,demand=lambda i:visible[min(i//6,240)])
        events,samples,_ = D.R.session(text,7,True,True,True,False,True)
        with self.assertRaises(ValueError):
            D.W.analyze(rows,2.,samples,events[5]["populations_sha256"],events[5],1,demand=True,edge=True)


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
        base = R.CMD+" -TurnLens -TurnTrack -TurnWork -TurnEdge"
        for suffix in (""," -TurnDemand -MeadowStock"," -TurnDemand -MeadowReuse"," -TurnDemand -TurnProof"):
            with self.assertRaises(ValueError):
                self.survey.settings(base+suffix)
        self.assertFalse(self.survey.authorized(base+" -TurnDemand",R.ENV,R.ROOT,R.RECORD,
                                               R.RECORD["child"],R.RECORD["pid"],22.))

    def test_trial_callback_and_native_oracle(self):
        opened = R.RECORD | dict(owner="core",job="o11-integration")
        closed = R.DONE | dict(owner="core",job="o11-integration")
        command = R.CMD.replace(R.T.__file__,self.survey.__file__)+" -TurnEdge"
        env = R.ENV.copy()
        env["UNWRITTEN_REVIEW_YIELD"] = str(R.ROOT/"Evidence"/"window-core-101.yield")
        rows,visible = D.native(edge=True)
        with patch.multiple(R,T=self.survey,RECORD=opened,CMD=command,ENV=env):
            text = D.joined(rows,demand=lambda i:visible[min(i//6,240)])
        # Core requires the native frame suffix on each work record.
        native = iter(rows)
        def frame(line):
            if "GENESIS_TURN_WORK " not in line:
                return line
            number = next(native)[1]["frame"]%1000
            return line.replace(R.PREFIX,R.PREFIX.rsplit("[",1)[0]+f"[{number:3d}]",1)
        text = "\n".join(map(frame,text.splitlines()))+"\n"
        def parse(data,window=closed):
            return self.receipt.parse(data,window,R.REV,lens=True,track=True,work=True,demand=True)
        report = parse(text)["demand"]
        self.assertGreater(report["edge_trial"]["triggers"],0)
        self.assertNotIn("edge_shadow",report)
        for altered in (text.replace(" -TurnEdge",""),text.replace('"edge": true','"edge": false')):
            with self.assertRaises(ValueError):
                parse(altered)
        with self.assertRaises(ValueError):
            parse(text,R.DONE)
