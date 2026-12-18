"""Synthetic native stage records on the same independently mocked sprint route."""
from copy import deepcopy
import hashlib
import json
import subprocess
import unittest

from . import TurnReceipt as R, TurnSurvey as T, TurnWork as W, TurnWorkPatch as Patch
from .TestTurnReceipt import CMD, DONE, PREFIX, REV, log, run_mock


def native():
    rows = []
    for seq in range(1,261):
        tick = 6*seq
        t = tick-120
        gone = t in (180,900)
        back = t in (540,1260)
        active = t < 0 or not 180 <= t%720 < 540
        additions = [[5101,1,144,13824,128,45000]] if seq == 1 else []
        if seq == 1 or back:
            additions.extend([[5000,1,144,13824,128,50000], [5202,0,144,13824,0,15000]])
        record = dict(seq=seq, frame=5000+tick, game=round(tick/60,7), wall_us=10**9+100000*seq,
                      stride=96, instance=128, scan=int(gone or bool(additions)), live=3 if active else 1,
                      destroyed=int(gone), update=420000 if gone or additions else 400,
                      retire=10000 if gone else 0, place=sum(x[-1] for x in additions),
                      setup=8000 if additions else 0, reg=80000 if additions else 0,
                      submit=200000 if additions else 0, added=additions, removed=[5202,5000] if gone else [])
        rows.append((0 if t <= 0 else (t-1)//360+1, record))
    return rows


def joined(rows, proof=False, demand=None):
    records = run_mock(lens_mode=True, track=True, work=True, proof=proof, demand=demand)
    text = log(records, lens_mode=True, track=True)
    extra = " -TurnProof" if proof else " -TurnDemand" if demand is not None else ""
    text = text.replace(" -TurnTrack", " -TurnTrack -TurnWork"+extra)
    messages = text.splitlines()
    phase = 0
    output = []
    for line in messages:
        if T.PREFIX in line and phase <= 4:
            output.extend(PREFIX+"LogTemp: Display: GENESIS_TURN_WORK "+json.dumps(data)
                          for stage, data in rows if stage == phase)
            phase += 1
        output.append(line)
    return "\n".join(output)+"\n"


class TurnWork(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rows = native()
        cls.text = joined(cls.rows)
        events, cls.samples, _ = R.session(cls.text,7,True,True,True)
        cls.census = events[5]
        cls.digest = cls.census["populations_sha256"]

    def test_checked_source(self):
        patch = Patch.patch()
        self.assertEqual(patch.count("--- a/"), 1)
        self.assertIn("WorldType==EWorldType::PIE && GetNetMode()==NM_Standalone",patch)
        self.assertEqual(hashlib.sha256(patch.encode()).hexdigest(),
                         "a95050279361f86cbf9899a75d5b4568f97213410ac61a220cf103f61c880505")
        subprocess.run(["git","apply","--check","--whitespace=error","-"], cwd=Patch.ROOT,
                       input=patch.encode(), timeout=10, check=True)
        original = (Patch.ROOT/Patch.S.MEADOW).read_text(encoding="utf8")
        with self.assertRaises(ValueError):
            Patch.generate(original+" ")
        result = Patch.generate(original)
        self.assertLess(result.index("Work->Placed"), result.index("if (Plants.IsEmpty()) return;"))
        self.assertLess(result.index("Observe(Plants,0)"), result.index("if (Plants.IsEmpty()) return;"))
        observe = result.index("Observe(Plants,Batch->InstancingRandomSeed)")
        self.assertLess(result.index("Batch->RegisterComponent();"), observe)
        self.assertLess(observe, result.index("Batch->AddInstances("))
        self.assertLess(result.index("AddInstances("), result.index("Work->Submitted"))
        self.assertLess(result.index("Added>=4"), result.rindex("TurnScope.Emit"))

    def test_bound_lens_track_work(self):
        report = R.parse(self.text,DONE,REV,lens=True,track=True,work=True)
        data = report["work"]
        self.assertEqual(data["updates"],240)
        self.assertEqual(data["scans"],4)
        self.assertEqual(data["returned_placement_ns"],100000)
        self.assertEqual(data["cumulative_input_capacity_bytes"],4*13824)
        self.assertEqual(data["cumulative_input_used_bytes"],192)
        self.assertEqual(data["cumulative_bare_capacity_bytes"],2*13824)
        self.assertEqual(data["peak_live_instance_array_capacity_at_submission_bytes"],256)
        self.assertEqual(data["stages"]["place"]["sum_ns"],130000)
        self.assertEqual(data["stages"]["reg"]["sum_ns"],160000)
        self.assertEqual(data["retention"]["populated_returns"],2)
        self.assertEqual([m["candidate_hits"] for m in data["retention"]["models"]],[2,2,0])
        self.assertIsNone(data["avoided_work_ns"])
        self.assertNotIn("populations_sha256", json.dumps(report))

    def test_controls(self):
        for f in ("", " -TurnLens", " -TurnTrack"):
            with self.assertRaises(ValueError):
                T.settings(CMD+f+" -TurnWork")
        with self.assertRaises(ValueError):
            R.parse(self.text,DONE,REV,lens=True,track=True)
        for a,b in (("-TurnWork",""), ("LogTemp: Display: GENESIS_TURN_WORK","LogPython: GENESIS_TURN_WORK"),
                    ("game_s","other"), ("populations_sha256","extra"), ("TURN_WORK ","TURN_WORK unknown ")):
            self.assertIn(a,self.text)
            with self.assertRaises(ValueError):
                R.parse(self.text.replace(a,b,1),DONE,REV,lens=True,track=True,work=True)

    def test_adversarial_sequences(self):
        for index, field, value in ((0,"seq",0),(1,"frame",5009),(2,"wall_us",1),(100,"game",0),
                (0,"stride",64),(0,"instance",False),(0,"update",2000),(20,"live",4),(49,"removed",[5000]),
                (49,"destroyed",0),(49,"scan",0),(109,"added",[[5202,0,144,13824,1,65000]]),
                (99,"reg",1),(109,"place",1),(109,"extra",1),(0,"added",[[5101,0,144,0,0,0]])):
            rows = deepcopy(self.rows)
            rows[index][1][field] = value
            with self.subTest(index=index, field=field), self.assertRaises(ValueError):
                W.analyze(rows,2.,self.samples,self.digest,self.census,1)

    def test_core_editor_frames_do_not_replace_world_ticks(self):
        rows = deepcopy(self.rows)
        for _, row in rows[15:]:
            row["frame"] += 2
        gaps = []
        W.analyze(rows,2.,self.samples,self.digest,self.census,1,editor_gaps=gaps)
        self.assertEqual(gaps,[2])
        with self.assertRaises(ValueError):
            W.analyze(rows,2.,self.samples,self.digest,self.census,1)
        with self.assertRaises(ValueError):
            W.analyze(rows[:15]+rows[16:],2.,self.samples,self.digest,self.census,1,editor_gaps=[])
        rows[16][1]["frame"] += 4
        with self.assertRaises(ValueError):
            W.analyze(rows,2.,self.samples,self.digest,self.census,1,editor_gaps=[])
        for rows in (self.rows[:-2], self.rows[1:], self.rows[:40]+self.rows[41:],
                     [(1,self.rows[0][1])]+self.rows[1:]):
            with self.assertRaises(ValueError):
                W.analyze(rows,2.,self.samples,self.digest,self.census,1)
        samples = deepcopy(self.samples)
        samples[180][-1], samples[181][-1] = samples[181][-1], samples[180][-1]
        with self.assertRaises(ValueError):
            W.analyze(self.rows,2.,samples,self.digest,self.census,1)
        with self.assertRaises(ValueError):
            W.analyze(self.rows,2.,self.samples,"1"*64,self.census,1)


if __name__ == "__main__":
    unittest.main()
