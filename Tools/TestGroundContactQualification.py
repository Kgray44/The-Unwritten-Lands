"""Portable admission/result tests; fake logs prove parser behavior only."""
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import Mock,patch
import GroundContactQualification as G

JOB={"id":254,"sha":"a"*40,"lantern_private":{"receipt_sha256":"b"*64}}
ROOT=Path("D:/UnwrittenLands")

class File:
    def __init__(self,name,exists=True):self.name=name;self.present=exists
    def exists(self):return self.present

def engine(staged=False):
    active=File("active",staged);pending=File("pending",False);latest=File("latest")
    mapping={"active":JOB,"latest":{"id":253} if staged else JOB,ROOT/"Evidence"/"254-verified.json":JOB}
    return SimpleNamespace(D_ONLY=True,ROOT=ROOT,LOG=ROOT/"Evidence",ACTIVE=active,PENDING=pending,LATEST=latest,
                           load=lambda path:mapping[path.name if isinstance(path,File) else path],
                           matches_build=lambda text,job:"GENESIS_BUILD Build 254 revision=aaaaaaaa" in text)

class Admission(unittest.TestCase):
    def test_exact_active_or_exact_verified_latest_only(self):
        e=engine()
        self.assertTrue(G.exact_job(JOB,e,staged=False))
        self.assertFalse(G.exact_job(JOB,e,staged=True))
        e.PENDING.present=True
        self.assertFalse(G.exact_job(JOB,e,staged=False))
        s=engine(True)
        self.assertTrue(G.exact_job(JOB,s,staged=True))
        self.assertFalse(G.exact_job(JOB,s,staged=False))
        self.assertFalse(G.exact_job({**JOB,"sha":"c"*40},s,staged=True))
        s.D_ONLY=False
        self.assertFalse(G.exact_job(JOB,s,staged=True))
        self.assertFalse(G.exact_job({**JOB,"lantern_private":{}},e,staged=False))

    def test_staged_return_is_false_on_failure_and_yield(self):
        for status in ("FAIL","YIELDED","PASS"):
            with patch.object(G,"execute",return_value={"status":status}):
                self.assertIs(G.qualify_staged(JOB,engine(True)),status=="PASS")

    def test_fresh_isolated_profile_names_and_bad_attempt(self):
        row=G.paths(JOB,engine(),"dry","123456789012345")
        self.assertTrue(row["profile"].name.startswith("BookRoute-LanternGroundContact-dry-254-"))
        self.assertEqual(row["profile"].parent,ROOT/"Tests")
        self.assertNotEqual(row["profile"],G.paths(JOB,engine(),"wet","123456789012345")["profile"])
        with self.assertRaises(ValueError):G.paths(JOB,engine(),"../wet","123456789012345")

class Evidence(unittest.TestCase):
    def setUp(self):
        self.commands="1:Genesis.BookRoute LanternValleys,2:Genesis.BookRoute LanternTwin,3:Genesis.BookRoute LanternResume,4:Genesis.BookRoute LanternSiteDense,5:Genesis.BookRoute LanternGroundDry,6:Input.+key W,7:Input.-key W,8:Shot"
        self.text="\n".join(["GENESIS_BUILD Build 254 revision=aaaaaaaa",self.commands,"LogExit: Exiting.","Log file closed,","GROUND_WITNESS_SOLE speed=300",
            *[f"LANTERN_ROUTE command={c} ok=1" for c in ("LanternValleys","LanternTwin","LanternResume","LanternSiteDense","LanternGroundDry")],
            *[f'CsvExecCommand : {part.split(":",1)[1]}" [Frame {part.split(":",1)[0]}]' for part in self.commands.split(",")]])
    def test_native_checks_reject_truncation_bad_sha_wrong_weather_bad_route(self):
        e=engine()
        self.assertTrue(G.native_log_ok(self.text,JOB,e,self.commands,"dry"))
        for text in (self.text.replace("aaaaaaaa","bbbbbbbb"),self.text.replace("Log file closed,",""),
                     self.text+"\nGENESIS_SMOKE YIELD",self.text.replace("LanternGroundDry ok=1","LanternGroundDry ok=0"),
                     self.text.replace('CsvExecCommand : Input.+key W"', 'CsvExecCommand : Input.+key D"')):
            self.assertFalse(G.native_log_ok(text,JOB,e,self.commands,"dry"))
        self.assertFalse(G.native_log_ok(self.text,JOB,e,self.commands,"wet"))

    def test_results_require_both_phases_capture_and_unchanged_hash(self):
        rows=[{"weather":w,"status":"PASS","exit":0,"overlap":False,"log":w+".log",
               "process":w+".process","profile":w,"log_sha256":"same","process_sha256":"same",
               "capture":{"path":"capture","sha256":"same"}} for w in G.WEATHERS]
        w=SimpleNamespace(load=lambda p:{"SOLE":[{"speed":"300"}]},
                          validate=lambda *a,**k:print("PASS packaged ground witness: unit fixture"))
        with patch.object(G,"digest",return_value="same"),patch.object(G,"screenshot",return_value=rows[0]["capture"]):
            self.assertIn("event_counts",G.validate_pair(rows,w))
            for invalid in ([rows[0]],[rows[0],dict(rows[1],status="YIELDED")],
                            [rows[0],dict(rows[1],log_sha256="changed")],
                            [rows[0],dict(rows[1],capture={})]):
                with self.assertRaises(RuntimeError):G.validate_pair(invalid,w)
            w.load=lambda p:{"SOLE":[{"speed":"nan"}]}
            with self.assertRaises(RuntimeError):G.validate_pair(rows,w)

    def test_route_from_exact_source(self):
        source=("import sys\nprint('1:Genesis.BookRoute LanternGroundDry,2:Input.+key W,3:Input.-key W,4:Shot')").encode()
        route,frames=G.route(source,"dry")
        self.assertEqual(frames,4)
        self.assertIn("Input.+key W",route)
        with self.assertRaises(RuntimeError):G.route(source,"wet")
        with self.assertRaises(RuntimeError):G.route(b"print('1:exec arbitrary')","dry")

if __name__=="__main__":unittest.main()
