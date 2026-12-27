"""Portable scheduler simulations. No live queue, worker, editor or native proof."""
import argparse
import contextlib
import hashlib
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import FoundryScheduler as Q
import FoundrySchedulerState as S
from Foundry import FIELDS, git, submit
from FoundryBatch import freeze

BASE="a"*40
def routine(**kw):
    return dict(id="windward",baseline=BASE,profile="default",assets=[],cases=["Material","Quartermaster","Artisan"],max_batch=12,enabled=True,compatibility="Solo Windward",**kw)
def record(root,i,depends=(),files=None,tests=("Material",),commit=None):
    key=f"{i:032x}";p=root/"Pending"/(key+".json")
    row=dict(id=key,repository="Kgray44/The-Unwritten-Lands",source=str(root/"checkout"),base=BASE,commit=commit or f"{i:040x}",files=files or [f"Source/{i}.cpp"],
             sample=False,status="pending",profile="default",compatibility="Solo Windward",depends=list(depends),assets=[],tests=list(tests),project="simulated",expected="simulated")
    S.atomic(p,row);return key,row

class Fake:
    """Deterministic stage outcomes, deliberately no native or process launch."""
    def __init__(self,blocks=False):
        self.calls=[];self.blocks=blocks;self.codes={};self.result_complete=True
    def busy(self):return self.blocks
    def run(self,stage,c,started,ad):
        self.calls.append((stage,c["ids"]))
        return self.codes.get(stage,0)
    def batch(self,c):
        batch=c["id"];folder=self.root/"Active"/batch
        hashes={}
        for k in c["ids"]:
            path=folder/(k+".json")
            row,_=S.pending(self.root,k)
            row.update(batch=batch,status="active",reviewedRecordSha256=c["record_sha256"][k])
            S.atomic(path,row)
            hashes[k]=Q.digest(path)
        b=dict(batch=batch,combined="f"*40,ids=c["ids"],profile=c["routine"]["profile"],baseline=c["routine"]["baseline"],status="frozen",scheduler_claim=c["id"],active_record_sha256=hashes)
        S.atomic(folder/"batch.json",b);return b
    def sessions(self,c):return set()
    def results(self,c,before):
        return dict(complete=self.result_complete,per_submission={k:dict(outcome="pass" if self.result_complete else "not_pass",tests={n:dict(outcome="pass" if self.result_complete else "not_run") for n in c["tests"][k]}) for k in c["accepted"]},evidence=[],simulated=True)

class CoreTest(unittest.TestCase):
    def setUp(self):
        # Explicitly isolated D: temporary queue, never production ROOT.
        self.tmp=tempfile.TemporaryDirectory(dir=str(Path(__file__).resolve().parents[1]))
        self.root=Path(self.tmp.name)/"Coordination"/"Integration"
        for n in ("Pending","Active","Blocked","Archive","Results"):(self.root/n).mkdir(parents=True,exist_ok=True)
        self.fake=Fake();self.fake.root=self.root
    def tearDown(self):self.tmp.cleanup()
    def register(self,**kw):
        r=routine();r.update(kw);return S.register_routine(self.root,r,0)
    def add(self,i,**kw):
        pr=kw.pop("priority",0);key,row=record(self.root,i,**kw)
        return S.admit(self.root,key,row["commit"],"windward",pr)
    def tick(self,at=None):
        return Q.run_once(self.root,self.fake,clock=(lambda:at) if at is not None else Q.now)
    def only_claim(self):return next(iter(S.records(self.root,"Claims").values()))
    def test_manual_bootstrap_and_configured_auto(self):
        self.assertEqual(S.read_control(self.root)["mode"],"manual")
        self.assertEqual(self.tick(),"manual");self.register()
        self.assertEqual(S.read_control(self.root)["mode"],"auto")
        self.add(1);self.assertEqual(self.tick(),"ready")
        self.assertEqual(self.fake.calls[0][0],"freeze")
        for x in ("prepare","build","test"):self.tick()
        self.assertEqual([x[0] for x in self.fake.calls],["freeze","prepare","build","test"])
        self.assertEqual(self.only_claim()["state"],"completed")
        self.assertFalse(self.only_claim()["publication_authority"])
    def test_explicit_manual_preserved_and_request(self):
        S.set_control(self.root,"manual",0);self.register();self.assertEqual(S.read_control(self.root)["mode"],"manual")
        g=self.add(1);self.assertEqual(self.tick(),"manual")
        c=S.request_run(self.root,1,g["id"]);self.assertEqual(c["request"]["target"],g["id"])
        with self.assertRaises(ValueError):S.request_run(self.root,1)
        self.assertEqual(self.tick(),"ready");self.assertIsNone(S.read_control(self.root)["request"])
    def test_registry_rejects_arbitrary_commands(self):
        r=routine();r["command"]=["evil.exe"]
        with self.assertRaises(ValueError):S.register_routine(self.root,r,0)
        self.register();key,row=record(self.root,1,tests=["Fault"])
        with self.assertRaises(ValueError):S.admit(self.root,key,row["commit"],"windward")
        changed=routine();changed["baseline"]="b"*40
        with self.assertRaises(ValueError):S.register_routine(self.root,changed,1)
    def test_priority_aging_dependencies_and_conflict(self):
        self.register();a=self.add(1,files=["Source/shared.cpp"],priority=-2)
        b=self.add(2,depends=[a["id"]],files=["Source/shared.cpp"],priority=2)
        c=self.add(3,files=["Source/shared.cpp"])
        d=self.add(4,priority=1)
        selected,reasons=Q.plan_candidates(self.root)
        self.assertEqual([x[0]["id"] for x in selected][:2],[a["id"],b["id"]])
        self.assertIn(d["id"],[x[0]["id"] for x in selected]);self.assertIn(c["id"],reasons)
        old=dict(a,queued_at=a["queued_at"]-10000);S.atomic(S.grant_path(self.root,a["id"]),old)
        selected,_=Q.plan_candidates(self.root);self.assertEqual(selected[0][0]["id"],a["id"])
    def test_tampered_same_commit_and_missing_dependency(self):
        self.register();a=self.add(1);self.add(2,depends=["a"*32]);c=self.add(3)
        filename=self.root/"Pending"/(a["id"]+".json");row=S.load(filename);row["tests"]=["Artisan"];S.atomic(filename,row)
        selected,reasons=Q.plan_candidates(self.root)
        self.assertEqual([x[0]["id"] for x in selected],[c["id"]])
        self.assertIn("bytes changed",reasons[a["id"]])
        self.assertTrue(any("dependency" in x for x in reasons.values()))
    def test_pause_drain_and_operator_cas(self):
        self.register();a=self.add(1);b=self.add(2)
        S.set_grant(self.root,b["id"],1,status="held")
        with self.assertRaises(ValueError):S.set_grant(self.root,b["id"],1,priority=2)
        self.tick();S.set_control(self.root,"paused",1);self.assertEqual(self.tick(),"paused")
        S.set_control(self.root,"draining",2)
        for _ in range(3):self.tick()
        self.assertEqual(self.tick(),"drained");self.assertEqual(S.read_control(self.root)["mode"],"manual")
        self.assertEqual(S.load(S.grant_path(self.root,b["id"]))["status"],"held")
    def test_player_yield_bounded_retry(self):
        self.register();self.add(1);self.fake.blocks=True
        self.assertEqual(self.tick(),"player-or-native-busy");self.assertFalse(self.fake.calls)
        self.fake.blocks=False;self.fake.codes["freeze"]=75
        for i in range(Q.MAX_YIELDS):self.tick(1000+i*100)
        c=self.only_claim();self.assertEqual(c["state"],"held")
        self.assertEqual(len(self.fake.calls),Q.MAX_YIELDS)
        S.retry(self.root,c["id"],c["attempt"]);self.fake.codes["freeze"]=0
        self.assertEqual(self.tick(2000),"ready")
    def test_failed_or_partial_result_never_complete(self):
        self.register();self.add(1);self.fake.result_complete=False
        for _ in range(4):self.tick()
        c=self.only_claim();self.assertEqual(c["state"],"failed")
        self.assertEqual(c["result"]["per_submission"][c["ids"][0]]["outcome"],"not_pass")
        S.retry(self.root,c["id"],1);self.fake.result_complete=True
        self.assertEqual(self.tick(),"completed")
        self.assertEqual(len(list((S.directory(self.root)/"Attempts"/c["id"]).glob("*/exit.json"))),5)
    def test_retry_cannot_create_second_active_claim(self):
        self.register(max_batch=1);a=self.add(1);self.fake.codes["prepare"]=1
        self.tick();self.tick();failed=self.only_claim()
        self.assertEqual(failed["state"],"failed")
        b=self.add(2);self.fake.codes["prepare"]=0;self.tick()
        with self.assertRaisesRegex(ValueError,"Another active claim"):S.retry(self.root,failed["id"],1)
        self.assertEqual(S.load(S.claim_path(self.root,failed["id"]))["attempt"],1)
        for _ in range(3):self.tick()
        S.retry(self.root,failed["id"],1)
        self.assertEqual(self.tick(),"ready")
    def test_subset_exit_zero_and_write_only_no_full_pass(self):
        self.register();a=self.add(1,tests=["Material","Artisan"]);b=self.add(2,tests=["Material"])
        c=dict(batch="f"*32,combined="e"*40,ids=[a["id"],b["id"]],accepted=[a["id"],b["id"]],pins={g["id"]:g["commit"] for g in (a,b)},tests={a["id"]:["Material","Artisan"],b["id"]:["Material"]})
        runner=object.__new__(Q.ProductionRunner);runner.root=self.root
        from FoundryResults import outcomes
        S.atomic(self.root/"Active"/c["batch"]/"build.json",dict(combined=c["combined"],dll="d"*64))
        pair="a"*32;profile=str(self.root.parent.parent/"Tests"/("WayfinderTest-Foundry-"+pair))
        for sid,phase,pid in (("1"*32,"Write",101),("2"*32,"Read",102)):
            path=self.root/"Results"/c["batch"]/sid
            log=path/"Unreal.log";path.mkdir(parents=True)
            txt=f"FOUNDRY_BEGIN pid={pid} index=0 case=Material world=1 clean=1\nFOUNDRY_RESULT pid={pid} index=0 case=Material phase={phase} outcome=pass seconds=0.03 detail=synthetic\nFOUNDRY_END pid={pid} count=1\nLogExit: Exiting."
            log.write_text(txt)
            q=dict(session=sid,batch=c["batch"],combined=c["combined"],pair=pair,pid=pid,dll="d"*64,started=1000.+pid,profile=profile,phase=phase,exit=0,results=outcomes(txt,pid,["Material"],phase,0),evidence=[str(log)])
            S.atomic(path/"pid.json",dict(pid=pid,started=q["started"],profile=profile))
            S.atomic(path/"session.json",q)
            for g in (a,b):S.atomic(path/(g["id"]+".json"),dict(**q,id=g["id"],revision=g["commit"],tests=[dict(name=n,outcome="pass" if n=="Material" else "skipped") for n in c["tests"][g["id"]]]))
            proof=runner.results(c,[])
            self.assertFalse(proof["complete"]);self.assertEqual(proof["per_submission"][a["id"]]["outcome"],"not_pass")
            self.assertEqual(proof["per_submission"][b["id"]]["outcome"],"pass" if phase=="Read" else "not_pass")
    def view_and_cli(self, player=False):
        import io
        import FoundryPanelModel as panel
        import FoundryOperator as operator
        host = self.root.parent.parent
        def observe(*args):
            return dict(player=player, busy=player, worker="fixture")
        with patch.object(panel, "observe_machine", observe):
            snapshot = panel.read_snapshot(self.root, S, host, observer=observe)
            output = io.StringIO()
            self.assertEqual(operator.main(["--root", str(self.root), "status"], S, host, output), 0)
        return panel.summary(snapshot), output.getvalue()

    def test_blocked_reason_requires_matching_revision(self):
        import FoundryOperator as operator
        key, item = record(self.root, 1)
        folder = self.root / "Blocked"
        (self.root / "Pending" / (key + ".json")).rename(folder / (key + ".json"))
        path = folder / (key + ".reason.json")
        note = dict(id=key, status="blocked", reason="special profile under review", revision=BASE)
        S.atomic(path, note)
        self.assertNotIn(note["reason"], self.view_and_cli()[1])
        S.atomic(path, dict(note, revision=item["commit"]))
        self.assertIn(note["reason"], self.view_and_cli()[1])
        del note["revision"]
        S.atomic(path, note)
        self.assertIn("Unpinned", operator.blocked_records(self.root, S)[key]["reason"])

    def test_recovery_hold_visible_until_reconciled(self):
        self.register()
        grant = self.add(1)
        chosen, _ = Q.plan_candidates(self.root)
        with S.mutex(self.root):
            claim = Q.begin_claim(self.root, chosen, 100)
            claim.update(state="running", child=dict(pid=9999999, started=1), stage_runs=1)
            Q.set_claim(self.root, claim)
        self.assertEqual(self.tick(), "recovery-hold")
        key = claim["id"]
        for view in self.view_and_cli():
            self.assertIn("Recovery hold", view)
            self.assertIn(key, view)
            self.assertIn("reconcile", view)
            self.assertNotIn("No active claim", view)
        with self.assertRaises(ValueError):
            S.admit(self.root, grant["id"], grant["commit"], "windward")
        with self.assertRaises(ValueError):
            S.retry(self.root, key, 1)
        self.assertFalse(self.fake.calls)
        S.reconcile(self.root, key, 1, reviewed_no_owned_process=True)
        for view in self.view_and_cli():
            self.assertNotIn("Recovery hold", view)
        self.assertEqual(self.tick(), "no-eligible-work")
        self.assertFalse(self.fake.calls)
        S.retry(self.root, key, 1)
        for _ in range(4):
            self.tick()
        self.assertEqual(self.tick(), "no-eligible-work")
        retained = S.read_status(self.root)["claims"][key]
        self.assertEqual(retained["pins"], {grant["id"]: grant["commit"]})
        self.assertTrue(retained["result"]["complete"])
        self.assertEqual(retained["attempt"], 2)
        self.assertEqual([stage for stage, ids in self.fake.calls], ["freeze", "prepare", "build", "test"])

    @unittest.skipUnless(os.name == "nt", "exact gaming gate release requires Windows")
    def test_gaming_release_preserves_pause_and_player_priority(self):
        import FoundryGaming as gaming
        host = self.root.parent.parent
        self.register()
        self.add(1)
        control = S.set_control(self.root, "paused", 1)
        gaming.set_gaming(host, True)
        self.assertEqual(self.tick(), "gaming")
        for view in self.view_and_cli(player=True):
            for warning in ("Gaming Mode", "Player or grace", "Paused", "Worker stopped"):
                self.assertIn(warning, view)
        gaming.set_gaming(host, False)
        self.assertEqual(self.tick(), "paused")
        self.assertEqual(S.read_control(self.root), control)
        for view in self.view_and_cli(player=True):
            self.assertNotIn("Gaming Mode", view)
            self.assertIn("Player or grace", view)
            self.assertIn("Paused", view)
        S.set_control(self.root, "manual", control["generation"])
        self.fake.blocks = True
        self.assertEqual(self.tick(), "player-or-native-busy")
        self.fake.blocks = False
        self.assertEqual(self.tick(), "manual")
        self.assertFalse(self.fake.calls)
        for view in self.view_and_cli():
            self.assertIn("Manual", view)
            self.assertNotIn("Player or grace", view)

    def test_crash_receipt_recovery_hold(self):
        self.register();g=self.add(1)
        chosen,_=Q.plan_candidates(self.root)
        with S.mutex(self.root):
            c=Q.begin_claim(self.root,chosen,100)
            c.update(state="running",child=dict(pid=9999999,started=1),stage_runs=1)
            Q.set_claim(self.root,c)
        self.assertEqual(self.tick(),"recovery-hold")
        c=self.only_claim();self.assertTrue(c["uncertain"]);self.assertFalse(self.fake.calls)
        with self.assertRaises(ValueError):S.retry(self.root,c["id"],1)
        S.reconcile(self.root,c["id"],1,reviewed_no_owned_process=True)
        S.retry(self.root,c["id"],1);self.assertEqual(self.tick(),"ready")
    def test_live_identity_not_reclaimed_and_claim_first_lock(self):
        self.register();g=self.add(1);chosen,_=Q.plan_candidates(self.root)
        with S.mutex(self.root):
            c=Q.begin_claim(self.root,chosen,100);c.update(state="running",child=Q.identity(os.getpid()),stage_runs=1,attempt_runs=1)
            Q.set_claim(self.root,c)
        self.assertEqual(self.tick(),"in-flight-recovery-wait");self.assertFalse(self.fake.calls)
        with self.assertRaises(ValueError):S.set_grant(self.root,g["id"],2,status="cancelled")
    def test_actual_gaming_marker_blocks_even_fake_runner(self):
        self.register();self.add(1)
        (self.root.parent.parent/"gaming-mode.gate").write_text("test")
        self.assertEqual(self.tick(),"gaming");self.assertFalse(self.fake.calls)
        self.assertEqual(S.records(self.root,"Claims"),{})
    def test_durable_stage_exit_restart_replays_only_next_stage(self):
        self.register();self.add(1);chosen,_=Q.plan_candidates(self.root)
        with S.mutex(self.root):
            c=Q.begin_claim(self.root,chosen,100);c.update(state="running",child=dict(pid=9999999,started=1),stage_runs=1,attempt_runs=1)
            Q.set_claim(self.root,c)
        d=S.directory(self.root)/"Attempts"/c["id"]/"001-freeze"
        binding=dict(stage="freeze",claim=c["id"],attempt=1,stage_run=1)
        S.atomic(d/"start.json",dict(**binding,before_sessions=[]))
        S.atomic(d/"child.json",c["child"])
        c["start_sha256"]=Q.digest(d/"start.json");Q.set_claim(self.root,c)
        S.atomic(d/"exit.json",dict(**binding,start_sha256=c["start_sha256"],child=c["child"],code=0,finished=101))
        self.assertEqual(self.tick(102),"ready");self.assertEqual([x[0] for x in self.fake.calls],["prepare"])
        self.assertEqual(self.only_claim()["stage"],"build")
    def test_native_receipt_pair_rejects_stale_or_mismatched_case(self):
        # Exercise real metadata validator, not native. Older same-batch
        # files are explicitly outside this attempt.
        self.register();g=self.add(1);c=dict(batch="f"*32,combined="e"*40,ids=[g["id"]],accepted=[g["id"]],pins={g["id"]:g["commit"]},tests={g["id"]:["Material"]})
        runner=object.__new__(Q.ProductionRunner);runner.root=self.root
        result=self.root/"Results"/c["batch"]
        (result/"stale").mkdir(parents=True)
        S.atomic(self.root/"Active"/c["batch"]/"build.json",dict(combined=c["combined"],dll="d"*64))
        pair="a"*32;profile=str(self.root.parent.parent/"Tests"/("WayfinderTest-Foundry-"+pair))
        for sid,phase,pid in (("1"*32,"Write",101),("2"*32,"Read",102)):
            from FoundryResults import outcomes
            log=result/sid/"Unreal.log";log.parent.mkdir(parents=True)
            text=f"FOUNDRY_BEGIN pid={pid} index=0 case=Material world=1 clean=1\nFOUNDRY_RESULT pid={pid} index=0 case=Material phase={phase} outcome=pass seconds=0.03 detail=synthetic\nFOUNDRY_END pid={pid} count=1\nLogExit: Exiting."
            log.write_text(text)
            q=dict(session=sid,batch=c["batch"],combined=c["combined"],pair=pair,pid=pid,dll="d"*64,started=1000.+pid,profile=profile,phase=phase,exit=0,results=outcomes(text,pid,["Material"],phase,0),evidence=[str(log)])
            S.atomic(result/sid/"pid.json",dict(pid=pid,started=q["started"],profile=profile))
            S.atomic(result/sid/"session.json",q)
            S.atomic(result/sid/(g["id"]+".json"),dict(**q,id=g["id"],revision=g["commit"],tests=[dict(name="Material",outcome="pass")]))
        proof=runner.results(c,["stale"]);self.assertTrue(proof["complete"]);self.assertEqual(len(proof["evidence"]),9)
        f=result/("2"*32)/(g["id"]+".json");x=S.load(f);x["pid"]=101;S.atomic(f,x)
        with self.assertRaisesRegex(ValueError,"per-submission"):runner.results(c,["stale"])
    def test_paired_receipt_integrity_review_controls(self):
        self.register();g=self.add(1)
        c=dict(batch="f"*32,combined="e"*40,ids=[g["id"]],accepted=[g["id"]],pins={g["id"]:g["commit"]},tests={g["id"]:["Material"]})
        runner=object.__new__(Q.ProductionRunner);runner.root=self.root
        from FoundryResults import outcomes
        result=self.root/"Results"/c["batch"];pair="a"*32
        profile=str(self.root.parent.parent/"Tests"/("WayfinderTest-Foundry-"+pair))
        build=self.root/"Active"/c["batch"]/"build.json"
        controls=("consistent","wrong_build","wrong_build_rev","wrong_start","wrong_pid","wrong_profile","duplicate","row_profile","row_start","row_exit","row_evidence","row_actual","reversed_start","unknown_phase","orphan_session")
        for control in controls:
            with self.subTest(control=control):
                S.atomic(build,dict(combined=("a"*40 if control=="wrong_build_rev" else c["combined"]),dll=("a"*64 if control=="wrong_build" else "d"*64)))
                for sid,phase,pid in (("1"*32,"Write",101),("2"*32,"Read",102)):
                    log=result/sid/"Unreal.log";log.parent.mkdir(parents=True,exist_ok=True)
                    txt=f"FOUNDRY_BEGIN pid={pid} index=0 case=Material world=1 clean=1\nFOUNDRY_RESULT pid={pid} index=0 case=Material phase={phase} outcome=pass seconds=0.03 detail=synthetic\nFOUNDRY_END pid={pid} count=1\nLogExit: Exiting."
                    log.write_text(txt)
                    read=phase=="Read"
                    session_profile=(profile+"-other" if control=="wrong_profile" and read else profile)
                    started=(1000. if control=="reversed_start" and read else 1000.+pid)
                    q=dict(session=sid,batch=c["batch"],combined=c["combined"],pair=pair,pid=pid,dll="d"*64,started=started,profile=session_profile,phase=("Unknown" if control=="unknown_phase" and read else phase),exit=0,results=outcomes(txt,pid,["Material"],phase,0),evidence=[str(log)])
                    S.atomic(log.parent/"pid.json",dict(pid=pid+3 if control=="wrong_pid" and read else pid,started=started+50 if control=="wrong_start" and read else started,profile=session_profile))
                    S.atomic(log.parent/"session.json",q)
                    row=dict(**q,id=g["id"],revision=g["commit"],tests=[dict(name="Material",**q["results"]["Material"])])
                    if control=="duplicate":row["tests"]*=2
                    if read:
                        if control=="row_profile":row["profile"]=profile+"-other"
                        if control=="row_start":row["started"]+=5
                        if control=="row_exit":row["exit"]=1
                        if control=="row_evidence":row["evidence"]=[]
                        if control=="row_actual":row["tests"][0]["actual"]="forged"
                    S.atomic(log.parent/(g["id"]+".json"),row)
                if control=="orphan_session":(result/("3"*32)).mkdir()
                if control=="consistent":
                    proof=runner.results(c,[]);self.assertTrue(proof["complete"]);self.assertEqual(len(proof["evidence"]),9)
                    actual_claim=dict(c,record_sha256={g["id"]:g["record_sha256"]},build_proof_sha256=runner.test_snapshot(c))
                    self.assertTrue(runner.results(actual_claim,[])["complete"])
                    actual_claim["build_proof_sha256"]="b"*64
                    with self.assertRaisesRegex(ValueError,"since native dispatch"):runner.results(actual_claim,[])
                else:
                    with self.assertRaises(ValueError):runner.results(c,[])
        # A deferred Read before process launch is valid partial evidence, not
        # a successful cold recovery and not a fabricated PID.
        (result/("3"*32)).rmdir()
        path=result/("2"*32);(path/"pid.json").unlink();(path/"Unreal.log").unlink()
        q=dict(session="2"*32,batch=c["batch"],combined=c["combined"],pair=pair,pid=None,dll="d"*64,started=None,profile=None,phase="Read",exit=75,results=outcomes("",None,["Material"],"Read",75),evidence=[])
        S.atomic(path/"session.json",q);S.atomic(path/(g["id"]+".json"),dict(**q,id=g["id"],revision=g["commit"],tests=[dict(name="Material",**q["results"]["Material"])]))
        proof=runner.results(c,[]);self.assertFalse(proof["complete"]);self.assertEqual(proof["per_submission"][g["id"]]["outcome"],"not_pass")
    def test_blocked_run_now_does_not_starve_auto_independent(self):
        self.register();g=self.add(1,depends=["b"*32]);ind=self.add(2)
        S.request_run(self.root,1,g["id"])
        self.assertEqual(self.tick(),"ready")
        self.assertEqual(self.only_claim()["ids"],[ind["id"]])
        self.assertEqual(S.read_control(self.root)["request"]["target"],g["id"])
    def test_manual_freeze_cannot_be_adopted_and_active_row_tamper_holds(self):
        self.register();g=self.add(1);chosen,_=Q.plan_candidates(self.root)
        with S.mutex(self.root):c=Q.begin_claim(self.root,chosen,100)
        batch="f"*32;folder=self.root/"Active"/batch
        row,_=S.pending(self.root,g["id"]);row.update(batch=batch,status="active")
        S.atomic(folder/(g["id"]+".json"),row)
        manifest=dict(batch=batch,combined="f"*40,baseline=BASE,profile="default",ids=c["ids"],status="frozen")
        S.atomic(folder/"batch.json",manifest)
        self.assertIsNone(Q.inspect_batch(self.root,c))
        row["reviewedRecordSha256"]=c["record_sha256"][g["id"]]
        S.atomic(folder/(g["id"]+".json"),row)
        manifest.update(scheduler_claim=c["id"],active_record_sha256={g["id"]:Q.digest(folder/(g["id"]+".json"))})
        S.atomic(folder/"batch.json",manifest)
        self.assertEqual(Q.inspect_batch(self.root,c),manifest)
        row["tests"]=["Artisan"];S.atomic(folder/(g["id"]+".json"),row)
        self.assertIsNone(Q.inspect_batch(self.root,c))
        # Even replacing the manifest hash cannot redefine reviewed source metadata.
        row["tests"]=c["tests"][g["id"]];row["expected"]="forged expectation"
        S.atomic(folder/(g["id"]+".json"),row)
        manifest["active_record_sha256"][g["id"]]=Q.digest(folder/(g["id"]+".json"))
        S.atomic(folder/"batch.json",manifest)
        self.assertIsNone(Q.inspect_batch(self.root,c))
    def test_orphan_attempt_dir_holds_without_dispatch(self):
        self.register();g=self.add(1);chosen,_=Q.plan_candidates(self.root)
        with S.mutex(self.root):c=Q.begin_claim(self.root,chosen,100)
        path=S.directory(self.root)/"Attempts"/c["id"]/"001-freeze";path.mkdir(parents=True)
        self.assertEqual(self.tick(),"recovery_hold")
        self.assertFalse(self.fake.calls)
        self.assertEqual(self.only_claim()["state"],"recovery_hold")
    def test_wrong_attempt_exit_cannot_replay(self):
        self.register();g=self.add(1);chosen,_=Q.plan_candidates(self.root)
        with S.mutex(self.root):
            c=Q.begin_claim(self.root,chosen,100);c.update(state="running",child=dict(pid=9999999,started=1),stage_runs=1,attempt_runs=1);Q.set_claim(self.root,c)
        d=S.directory(self.root)/"Attempts"/c["id"]/"001-freeze"
        S.atomic(d/"start.json",dict(stage="freeze",claim=c["id"],attempt=1,stage_run=1,before_sessions=[]))
        S.atomic(d/"child.json",c["child"]);c["start_sha256"]=Q.digest(d/"start.json");Q.set_claim(self.root,c)
        S.atomic(d/"exit.json",dict(code=0,finished=101,claim="b"*32,stage="freeze",attempt=1,stage_run=1,start_sha256=c["start_sha256"],child=c["child"]))
        self.assertEqual(self.tick(),"recovery-hold");self.assertFalse(self.fake.calls)
    def test_recovery_requires_typed_attempt_and_actual_child_for_success(self):
        for control in ("valid","childless_success","bool_attempt","bool_stage_run","bool_pid","bool_started","invalid_started","childless_deferral","childless_deferral_with_child_file"):
            with self.subTest(control=control):
                # Separate queue per variant: no pre-existing active claim.
                with tempfile.TemporaryDirectory(dir=str(Path(__file__).resolve().parents[1])) as d:
                    root=Path(d)/"Coordination"/"Integration"
                    for n in ("Pending","Active","Blocked","Archive","Results"):(root/n).mkdir(parents=True,exist_ok=True)
                    S.register_routine(root,routine(),0);key,row=record(root,1);S.admit(root,key,row["commit"],"windward")
                    runner=Fake();runner.root=root;chosen,_=Q.plan_candidates(root)
                    c=Q.begin_claim(root,chosen,100)
                    child=None if control.startswith("childless") else dict(pid=9999999,started=1)
                    if control=="bool_pid":child["pid"]=True
                    if control=="bool_started":child["started"]=True
                    if control=="invalid_started":child["started"]=-1
                    c.update(state="running",child=child,stage_runs=1,attempt_runs=1)
                    journal=S.directory(root)/"Attempts"/c["id"]/"001-freeze"
                    binding=dict(claim=c["id"],stage="freeze",attempt=1,stage_run=1)
                    S.atomic(journal/"start.json",dict(**binding,before_sessions=[]))
                    if child is not None or control=="childless_deferral_with_child_file":S.atomic(journal/"child.json",child or dict(pid=9999999,started=1))
                    c["start_sha256"]=Q.digest(journal/"start.json");Q.set_claim(root,c)
                    end=dict(**binding,start_sha256=c["start_sha256"],child=child,code=75 if control.startswith("childless_deferral") else 0,finished=101)
                    if control=="bool_attempt":end["attempt"]=True
                    if control=="bool_stage_run":end["stage_run"]=True
                    S.atomic(journal/"exit.json",end)
                    actual=Q.active_claim(root,runner)
                    current=S.load(S.claim_path(root,c["id"]))
                    if control=="valid":self.assertEqual((current["state"],current["stage"]),("ready","prepare"))
                    elif control=="childless_deferral":self.assertEqual(current["state"],"deferred")
                    else:self.assertEqual(current["state"],"recovery_hold")
                    self.assertFalse(runner.calls)
    def test_unknown_freeze_terminal_blocks_next_cohort(self):
        self.register(max_batch=1);self.add(1);self.add(2)
        self.fake.codes["freeze"]=1
        self.assertEqual(self.tick(),"recovery_hold")
        self.assertEqual(self.tick(),"recovery-hold")
        self.assertEqual(len(self.fake.calls),1)
    def test_held_terminal_grant_cannot_be_revived(self):
        self.register();g=self.add(1)
        S.set_grant(self.root,g["id"],1,status="skipped")
        with self.assertRaises(ValueError):S.set_grant(self.root,g["id"],2,status="ready")
        self.assertEqual(self.tick(),"no-eligible-work")

class AtomicClaimTest(unittest.TestCase):
    def test_actual_scheduler_freeze_exact_digest_and_claim(self):
        with tempfile.TemporaryDirectory(dir=str(Path(__file__).resolve().parents[1])) as folder,contextlib.chdir(folder):
            repo=Path.cwd();root=repo/"queue";git("init","-q")
            git("remote","add","origin","https://github.com/Kgray44/The-Unwritten-Lands.git")
            git("config","user.email","local@example.invalid");git("config","user.name","Local test");git("config","commit.gpgsign","false")
            git("commit","-q","--allow-empty","-m","base");base=git("rev-parse","HEAD")
            Path("a.cpp").write_text("a");git("add","a.cpp");git("commit","-qm","change")
            fields=dict.fromkeys(FIELDS,"default");fields["compatibility"]="Solo Windward"
            args=argparse.Namespace(**fields,base=base,head="HEAD",depends=[],assets=[],tests=["Material"],sample=False)
            p=submit(args,root);row=json.loads(p.read_bytes());r=routine();r["baseline"]=base
            S.register_routine(root,r,0);g=S.admit(root,row["id"],row["commit"],r["id"])
            selected,_=Q.plan_candidates(root);c=Q.begin_claim(root,selected,100)
            b=freeze(base,[row["id"]+":"+row["commit"]],"default",set(),repo,root,record_hashes={row["id"]:g["record_sha256"]},scheduler_claim=c["id"])
            self.assertEqual(S.validate_frozen(root,c,b),b)
            self.assertEqual(Q.inspect_batch(root,c),b)
            self.assertEqual(git("rev-parse","refs/foundry/"+b["batch"]),b["combined"])
            self.assertEqual(git("rev-parse","HEAD"),row["commit"])
    def test_tamper_after_review_same_commit_blocks_no_ref(self):
        with tempfile.TemporaryDirectory(dir=str(Path(__file__).resolve().parents[1])) as folder,contextlib.chdir(folder):
            repo=Path.cwd();root=repo/"queue";git("init","-q")
            git("remote","add","origin","https://github.com/Kgray44/The-Unwritten-Lands.git")
            git("config","user.email","local@example.invalid");git("config","user.name","Local test");git("config","commit.gpgsign","false")
            git("commit","-q","--allow-empty","-m","base");base=git("rev-parse","HEAD")
            Path("a.cpp").write_text("a");git("add","a.cpp");git("commit","-qm","change")
            args=argparse.Namespace(**dict.fromkeys(FIELDS,"default"),base=base,head="HEAD",depends=[],assets=[],tests=["Material"],sample=False)
            path=submit(args,root);original=hashlib.sha256(path.read_bytes()).hexdigest();row=json.loads(path.read_bytes())
            row["tests"]=["Artisan"];S.atomic(path,row)
            with self.assertRaisesRegex(ValueError,"No compatible contributions"):
                freeze(base,[row["id"]+":"+row["commit"]],"default",set(),repo,root,record_hashes={row["id"]:original})
            self.assertEqual(git("for-each-ref","refs/foundry"),"")
            reason=S.load(root/"Blocked"/(row["id"]+".reason.json"));self.assertIn("changed after review",reason["reason"])
            self.assertFalse((root/"Pending"/path.name).exists())
            self.assertEqual(git("rev-parse","HEAD"),row["commit"])

if __name__=="__main__":unittest.main()
