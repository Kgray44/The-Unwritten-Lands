"""Actual isolated scheduler and exact source export; compiler/native NOT_RUN."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import FoundryPortableBeam as P
import FoundryScheduler as Q
import FoundrySchedulerState as S
from TestFoundryScheduler import Fake, record, BASE

class Portable(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory(dir=P.HERE)
        self.root=Path(self.tmp.name)/"Coordination"/"Integration"
        for n in ("Pending","Active","Blocked","Results","Archive"):(self.root/n).mkdir(parents=True)
        self.r=dict(kind=P.KIND,id="beam",baseline=BASE,reviewed_source="b"*40,profile=P.PROFILE,assets=[],cases=[P.CASE],max_batch=1,enabled=True,compatibility=P.COMPATIBILITY)
    def tearDown(self):self.tmp.cleanup()
    def row(self):
        key,row=record(self.root,1,files=[P.QM+"TimberPattern.h"],tests=[P.CASE],commit=self.r["reviewed_source"])
        row.update(profile=P.PROFILE,compatibility=P.COMPATIBILITY)
        S.atomic(self.root/"Pending"/(key+".json"),row)
        return key,row
    def test_exact_registry_and_queue(self):
        S.register_routine(self.root,self.r,0)
        self.assertEqual(set(S.enabled_routines(S.registry(self.root))),{"beam"})
        key,row=self.row()
        S.admit(self.root,key,row["commit"],"beam")
        fake=Fake();fake.root=self.root
        self.assertEqual(Q.run_once(self.root,fake),"ready")
        self.assertEqual(Q.run_once(self.root,fake),"completed")
        self.assertEqual([s for s,ids in fake.calls],["freeze","test"])
        self.assertIn("portable Beam",next(iter(S.records(self.root,"Claims").values()))["reason"])
    def test_reject_cross_case_and_unknown_source(self):
        for changes in ({"cases":["Material"]},{"profile":"default"},{"max_batch":True},{"argv":["cmd"]}):
            with self.assertRaises(ValueError):S.valid_routine(dict(self.r,**changes))
        key,row=self.row()
        for changes in ({"commit":"c"*40},{"tests":["Quartermaster"]},{"files":["Tools/evil.py"]},{"depends":["f"*32]}):
            with self.assertRaises(ValueError):S.validate_pending(dict(row,**changes),self.r)
    def test_no_automatic_unapproved_grant(self):
        S.register_routine(self.root,self.r,0)
        self.row()
        self.assertEqual(Q.plan_candidates(self.root)[0],[])
    def test_real_exact_source_export(self):
        out=Path(self.tmp.name)/"source";out.mkdir()
        hashes=P.snapshot(P.HERE,"efc6338856dcd068269a64b63f8ab68c0ca3656d",out)
        self.assertIn(P.TEST+"Beam.cpp",hashes)
        self.assertIn(P.QM+"InstallationReceipt.h",hashes)
        self.assertNotIn(P.TEST+"RunBeam.py",hashes)
        self.assertTrue(all(P.digest(out/k)==v for k,v in hashes.items()))
    def test_exit_zero_does_not_make_receipt(self):
        c=dict(id="a"*32,batch="b"*32,combined="c"*40,ids=["1"*32])
        self.assertFalse(P.results(self.root,c,[])["complete"])
    def test_review_receipt_rejects_native_masquerade(self):
        c=dict(id="a"*32,batch="b"*32,combined="c"*40)
        q=dict(claim=c["id"],batch=c["batch"],combined=c["combined"],source_proof="e"*64,kind=P.KIND,publication_authority=False,native_executed=True)
        with self.assertRaises(ValueError):P.verify_result(q,c,"e"*64)

if __name__=="__main__":unittest.main()
