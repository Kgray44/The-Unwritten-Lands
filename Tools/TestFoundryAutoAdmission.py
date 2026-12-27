"""Standing auto-admission tests: isolated D: Git fixtures only."""
import argparse
import contextlib
import json
import tempfile
from pathlib import Path
import unittest

import Foundry as F
import FoundrySchedulerState as S
import FoundryAutoAdmission as A
import FoundryScheduler as Q

class AutoTest(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory(dir=str(Path(__file__).resolve().parents[1]))
        self.base=Path(self.tmp.name);self.root=self.base/"Coordination"/"Integration";self.repo=self.base/"Trusted"
        self.repo.mkdir()
        with contextlib.chdir(self.repo):
            F.git("init","-q");F.git("remote","add","origin","https://github.com/Kgray44/The-Unwritten-Lands.git")
            F.git("config","user.email","local@example.invalid");F.git("config","user.name","Local test");F.git("config","commit.gpgsign","false")
            F.git("commit","-q","--allow-empty","-m","base");self.rev=F.git("rev-parse","HEAD")
        self.routine=dict(id="windward",baseline=self.rev,profile="default",assets=[],cases=["Material","Artisan"],max_batch=12,enabled=True,compatibility="Solo Windward")
        S.register_routine(self.root,self.routine,0)
        self.policy=dict(id="trusted-material",routine="windward",source_root=str(self.repo),origin="https://github.com/Kgray44/The-Unwritten-Lands",project="Material",allowed_prefixes=["Source/UnwrittenLands/MaterialPractice/","docs/returns/Material/"],enabled=True)
        A.configure(self.root,self.policy,0)
    def tearDown(self):self.tmp.cleanup()
    def change(self,path="Source/UnwrittenLands/MaterialPractice/a.cpp",parent=None,depends=(),test="Material",project="Material",repo=None):
        repo=repo or self.repo
        with contextlib.chdir(repo):
            prev=parent or F.git("rev-parse","HEAD");f=Path(path);f.parent.mkdir(parents=True,exist_ok=True);f.write_text("source")
            F.git("add",path);F.git("commit","-qm","change")
            fields=dict.fromkeys(F.FIELDS,"default");fields.update(project=project,compatibility="Solo Windward")
            args=argparse.Namespace(**fields,base=prev,head="HEAD",depends=list(depends),assets=[],tests=[test],sample=False)
            p=F.submit(args,self.root)
            return p,json.loads(p.read_bytes())
    def test_eligible_auto_granted_once_without_per_task_operator(self):
        p,row=self.change()
        self.assertEqual(S.read_control(self.root)["mode"],"auto")
        result=A.scan(self.root,100)
        self.assertEqual(len(result),1);self.assertEqual(result[0]["admitted_by"],"standing_policy")
        self.assertEqual(result[0]["record_sha256"],__import__("hashlib").sha256(p.read_bytes()).hexdigest())
        self.assertEqual(A.scan(self.root,101),[])
        self.assertEqual(len(S.records(self.root,"Grants")),1)
        self.assertEqual(result[0]["commit"],row["commit"])
    def test_untrusted_checkout_and_outside_prefix(self):
        p,row=self.change("Tools/no.py")
        self.assertEqual(A.scan(self.root,100),[])
        rr=S.load(A.review_path(self.root,row["id"]));self.assertEqual(rr["status"],"manual_hold")
        self.assertIn("outside standing",rr["reason"])
        # Pending source path metadata points at an unknown checkout.
        row["source"]=str(self.base/"Unknown");row["id"]="e"*32
        S.atomic(self.root/"Pending"/(row["id"]+".json"),row)
        A.scan(self.root,101)
        self.assertIn("Unknown",S.load(A.review_path(self.root,row["id"]))["reason"])
    def test_build_infrastructure_inside_approved_prefix_is_manual(self):
        p,row=self.change("Source/UnwrittenLands/MaterialPractice/Material.Build.cs")
        self.assertEqual(A.scan(self.root,100),[])
        self.assertIn("infrastructure",S.load(A.review_path(self.root,row["id"]))["reason"])
        q=dict(self.policy,id="unsafe",allowed_prefixes=["Tools/"])
        with self.assertRaises(ValueError):A.configure(self.root,q,1)
        q=dict(self.policy,id="shared",allowed_prefixes=["Source/UnwrittenLands/UI/"])
        with self.assertRaises(ValueError):A.configure(self.root,q,1)
    def test_origin_changed_and_registry_file_manual(self):
        p,row=self.change("Source/UnwrittenLands/MaterialPractice/SharedRegistry.h")
        self.assertEqual(A.scan(self.root,100),[])
        self.assertIn("registry",S.load(A.review_path(self.root,row["id"]))["reason"])
        q,r=self.change("Source/UnwrittenLands/MaterialPractice/b.cpp")
        with contextlib.chdir(self.repo):F.git("remote","set-url","origin","https://github.com/unknown/untrusted.git")
        self.assertEqual(A.scan(self.root,101),[])
        self.assertIn("origin",S.load(A.review_path(self.root,r["id"]))["reason"])
    def test_dirty_source_then_retry_only_after_backoff(self):
        p,row=self.change();dirty=self.repo/"unexpected.txt";dirty.write_text("unsaved")
        self.assertEqual(A.scan(self.root,100),[])
        review=S.load(A.review_path(self.root,row["id"]));self.assertEqual(review["status"],"deferred")
        dirty.unlink()
        self.assertEqual(A.scan(self.root,101),[])
        self.assertEqual(len(A.scan(self.root,review["not_before"]+1)),1)
    def test_tampered_pending_between_reviews_never_auto_granted(self):
        p,row=self.change();dirty=self.repo/"unexpected.txt";dirty.write_text("unsaved")
        A.scan(self.root,100);dirty.unlink()
        row["tests"]=["Artisan"];S.atomic(p,row)
        self.assertEqual(A.scan(self.root,1000),[]);rr=S.load(A.review_path(self.root,row["id"]))
        self.assertIn("resubmit a new ID",rr["reason"])
        self.assertEqual(A.scan(self.root,2000),[]);self.assertEqual(S.load(A.review_path(self.root,row["id"])),rr)
    def test_atomic_snapshot_detects_tamper_after_validation(self):
        p,row=self.change();r,sha=S.pending(self.root,row["id"])
        A.exact_source(self.root,r,self.policy,self.routine)
        row["tests"]=["Artisan"];S.atomic(p,row)
        with self.assertRaisesRegex(ValueError,"Pending bytes changed"):
            A.auto_grant(self.root,r["id"],r,sha,self.policy,1,100)
        self.assertEqual(S.records(self.root,"Grants"),{})
    def test_manual_pause_gaming_and_no_policy(self):
        p,row=self.change()
        c=S.set_control(self.root,"manual",1);self.assertEqual(A.scan(self.root,100),[])
        c=S.set_control(self.root,"paused",c["generation"]);self.assertEqual(A.scan(self.root,100),[])
        c=S.set_control(self.root,"auto",c["generation"])
        marker=self.root.parent.parent/"gaming-mode.gate";marker.write_text("synthetic")
        self.assertEqual(A.scan(self.root,100),[]);marker.unlink()
        q=dict(self.policy,enabled=False);A.configure(self.root,q,1)
        self.assertEqual(A.scan(self.root,100),[])
        self.assertEqual(S.records(self.root,"Grants"),{})
    def test_disable_excludes_existing_unused_auto_grant_and_target(self):
        p,row=self.change();g=A.scan(self.root,100)[0]
        A.configure(self.root,dict(self.policy,enabled=False),1)
        chosen,reasons=Q.plan_candidates(self.root)
        self.assertEqual(chosen,[]);self.assertIn("Standing policy disabled",reasons[g["id"]])
        with self.assertRaisesRegex(ValueError,"Standing policy disabled"):S.request_run(self.root,1,g["id"])
        A.configure(self.root,self.policy,2)
        self.assertEqual(A.scan(self.root,101),[])
        self.assertEqual(Q.plan_candidates(self.root)[0][0][0]["id"],g["id"])
    def test_origin_rechecked_at_final_grant(self):
        p,row=self.change();r,sha=S.pending(self.root,row["id"])
        A.exact_source(self.root,r,self.policy,self.routine)
        with contextlib.chdir(self.repo):F.git("remote","set-url","origin","https://github.com/other/untrusted.git")
        with self.assertRaisesRegex(ValueError,"origin"):A.auto_grant(self.root,r["id"],r,sha,self.policy,1,100)
        self.assertEqual(S.records(self.root,"Grants"),{})
    def test_duplicate_json_record_not_admitted(self):
        p,row=self.change()
        raw=p.read_bytes().rstrip();p.write_bytes(raw[:-1]+b', "tests": ["Material"]}')
        with self.assertRaisesRegex(ValueError,"Duplicate JSON"):S.pending(self.root,row["id"])
        self.assertEqual(A.scan(self.root,100),[])
        self.assertEqual(S.records(self.root,"Grants"),{})
    def test_current_head_and_exact_git_delta(self):
        p,row=self.change();row["files"]=["Source/UnwrittenLands/MaterialPractice/forged.cpp"];S.atomic(p,row)
        self.assertEqual(A.scan(self.root,100),[])
        self.assertIn("delta differs",S.load(A.review_path(self.root,row["id"]))["reason"])
    def test_dependent_commit_from_same_reviewed_base(self):
        p,parent=self.change();self.assertEqual(len(A.scan(self.root,100)),1)
        q,child=self.change("Source/UnwrittenLands/MaterialPractice/b.cpp",parent["commit"],[parent["id"]])
        self.assertEqual(len(A.scan(self.root,101)),1)
        chosen,_=Q.plan_candidates(self.root)
        self.assertEqual([x[0]["id"] for x in chosen],[parent["id"],child["id"]])
    def test_scheduler_in_auto_grants_then_claims_without_operator_per_task(self):
        p,row=self.change()
        class Fake:
            def busy(self):return False
            def run(self,stage,c,started,attempt):return 0
            def batch(self,c):return dict(batch="f"*32,combined="e"*40,ids=c["ids"])
        self.assertEqual(Q.run_once(self.root,Fake(),clock=lambda:100),"ready")
        g=S.load(S.grant_path(self.root,row["id"]));self.assertEqual(g["admitted_by"],"standing_policy");self.assertTrue(g["claim"])
if __name__=="__main__":unittest.main()
