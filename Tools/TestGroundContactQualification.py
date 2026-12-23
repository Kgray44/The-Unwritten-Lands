"""Portable admission/result tests; fake logs prove parser behavior only."""
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import Mock,patch
import GroundContactQualification as G

YOUNG_ADOPTION="WILDWOOD_YOUNG code=414 form=Nursery_SpruceSeedling total=3 class=3\nLANTERN_YOUNG_ADOPT code=414 carrier=/Game/UnwrittenLands/Nursery.Spruce source=/Game/BlackAlder/Source.Source count=3 roots=0123456789abcdef visible=1 registered=1\nLANTERN_FINAL_READINESS PASS frames=1 wall=0.1 young_pairs=1 young_count=3"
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
            *[f'CsvExecCommand : {part.split(":",1)[1]}" [Frame {part.split(":",1)[0]}]' for part in self.commands.split(",")],YOUNG_ADOPTION])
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


class EditorGate(unittest.TestCase):
    def inventory(self):
        lines=["LANTERN_ROUTE command=LanternTwin ok=1","WOODLAND_REVEAL first=0 end=17 count=100",YOUNG_ADOPTION,
               "GROUND_WITNESS_INVENTORY codes=1023 live=100 leaves=60 stock_twigs=20"]
        lines.extend(f"GROUND_WITNESS_GROUP code={code} mesh=Actual count=10 registered=1 visible=1 hidden=0 async=0 tree=1 collision=0" for code in range(401,411))
        return "\n".join(lines)

    def test_inventory_requires_retained_actual_groups(self):
        text=self.inventory()
        self.assertEqual(G.inventory_evidence(text)["live"],100)
        for bad in (text.replace("visible=1","visible=0",1),text.replace("mesh=Actual count=10","mesh=Actual count=11",1),
                    text+"\nWILDWOOD_REGROWTH fallback=prior",text.replace("WOODLAND_REVEAL","PLANNED"),
                    text.replace("codes=1023","codes=1022")):
            self.assertIsNone(G.inventory_evidence(bad))

    def test_inventory_route_is_cheap_and_explicit(self):
        blob=b"print('1:Genesis.BookRoute LanternGroundInventory,1000:Shot')"
        self.assertEqual(G.route(blob,"dry",inventory_only=True)[1],1000)
        with self.assertRaises(RuntimeError):G.route(blob,"dry")
        with self.assertRaises(RuntimeError):G.route(b"print('1:Genesis.BookRoute LanternGroundInventory,1201:Shot')","dry",inventory_only=True)

    def run_gate(self,statuses,identity_change=False):
        from unittest.mock import patch,Mock
        import sys
        job={**JOB,"editor_ground_gate":True}
        e=engine(True)
        e.ROOT=ROOT/"Evidence"/"GroundPortableEditor"
        e.LOG=e.ROOT/"Evidence"
        e.SRC=e.ROOT/"Source"
        e.player_window=Mock();e.preflight=Mock();e.write=Mock()
        identity={"editor_dll_sha256":"verified","stamp_sha256":"verified"}
        project=e.SRC/"UnwrittenLands.uproject"
        calls=[]
        def run(*args,**kwargs):
            calls.append((args[3],kwargs["inventory_only"],kwargs["editor_project"]))
            return {"weather":"inventory" if kwargs["inventory_only"] else args[3],"status":statuses[len(calls)-1]}
        def attest(*a,**k):
            return project,({"editor_dll_sha256":"changed"} if identity_change and calls else identity)
        fake=SimpleNamespace(editor_identity=attest)
        with patch.dict(sys.modules,{"EditorFlightQualification":fake}),patch.object(G,"require_job"),patch.object(G,"editor_source_attestation",return_value="source"),patch.object(G,"witness_source",return_value=(b"witness",None)),patch.object(G,"phase",side_effect=run),patch.object(G,"editor_row_attested",return_value=True),patch.object(G,"editor_proof_passed",return_value=True),patch.object(G,"editor_failure_attested",return_value=True),patch.object(G,"validate_pair",return_value={"summary":"qualified"}):
            result=G.qualify_editor(job,e)
        self.assertEqual(e.write.call_args.args[0].name,"254-editor-ground-gate.json")
        self.assertEqual(result["runtime"],"editor_game")
        return result,calls

    def test_inventory_stops_before_expensive_native_contacts(self):
        for status in ("FAIL","YIELDED","BLOCKED"):
            result,calls=self.run_gate([status])
            self.assertEqual(result["status"],status)
            self.assertEqual(len(calls),1)
            self.assertTrue(calls[0][1])
        result,calls=self.run_gate(["PASS","PASS","PASS"])
        self.assertEqual(result["status"],"PASS")
        self.assertEqual([x[:2] for x in calls],[("dry",True),("dry",False),("wet",False)])

    def test_changed_editor_identity_is_blocked(self):
        result,calls=self.run_gate(["PASS"],identity_change=True)
        self.assertEqual(result["status"],"BLOCKED")
        self.assertEqual(len(calls),1)
if __name__=="__main__":unittest.main()
