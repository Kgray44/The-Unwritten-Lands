import pathlib
import sys
import unittest
import tempfile
import json
from types import SimpleNamespace
from unittest.mock import Mock
from unittest.mock import patch
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[2]/"Tools"))
import EditorFlightQualification as E

class EarlyFlightGateTest(unittest.TestCase):
    def test_stall_straight_bank_witnesses(self):
        template="LIVING_STALL_WITNESS turn={} release=1 bank_release={} after_s=3.4 zero_s=.2 alpha_max=40.1 bank_max={} recovery_s=.01 vertical_air=.4 range_m=30"
        # Exact production logs include leading zeros. 
        self.assertTrue(E.flight_metrics("LivingStallStraight",template.format(0,0,1)))
        self.assertTrue(E.flight_metrics("LivingStallBank",template.format(1,1,20)))
        self.assertIsNone(E.flight_metrics("LivingStallBank",template.format(1,0,20)))
        self.assertIsNone(E.flight_metrics("LivingStallStraight",template.format(0,0,1).replace("zero_s=.2","zero_s=.7")))
    def test_rejected_bank_trial_does_not_shadow_final_witness(self):
        good="LIVING_STALL_WITNESS turn=1 release=1 bank_release=1 after_s=4.6 zero_s=0.0 alpha_max=15.2 bank_max=42.3 recovery_s=3.5 vertical_air=.37 range_m=61.9"
        short=good.replace("after_s=4.6","after_s=2.7")
        self.assertIsNone(E.flight_metrics("LivingStallBank",short))
        self.assertTrue(E.flight_metrics("LivingStallBank",short+"\nKESTREL_NATURAL rejected\n"+good+"\nLIVING_STALL_RECOVERY PASS"))
        self.assertIsNone(E.flight_metrics("LivingStallBank",good+"\n"+short))
    def test_swoop_and_high_dive_requires_actual_climb_speed_and_contact(self):
        row="LIVING_SWOOP PASS rise_m=1.3 climb_ms=2.1 speed_before=25.0 speed_min=22.5 dry_landing=1"
        self.assertTrue(E.flight_metrics("LivingSwoop",row))
        self.assertIsNone(E.flight_metrics("LivingHighDive",row))
        self.assertTrue(E.flight_metrics("LivingHighDive",row.replace("25.0","42.0")))
        self.assertIsNone(E.flight_metrics("LivingSwoop",row.replace("dry_landing=1","dry_landing=0")))
    def test_source_plan_rejects_missing_modes(self):
        with patch.object(E.subprocess,"check_output",return_value='TEXT("Cruise")'):
            self.assertFalse(E.source_has_plan("a"*40))
        all_modes=" ".join('TEXT("'+m+'")' for _,m,_ in E.PLAN if m)
        with patch.object(E.subprocess,"check_output",return_value=all_modes):
            self.assertTrue(E.source_has_plan("a"*40))
    def test_exact_editor_receipt_full_required(self):
        job={"id":1,"sha":"a"*40}
        identity={"editor_dll_sha256":"b"*64}
        proof=dict(id=1,sha=job["sha"],runtime="editor_game",identity=identity,results=[
            dict(name=n,status="pass",exit=0,runtime="editor_game",token=t,flight_metrics={"witness":True}) for n,_,t in E.PLAN])
        with patch.object(E.Q,"valid_natural_receipt",return_value=True):
            self.assertTrue(E.proof_passed(job,proof,identity))
            self.assertFalse(E.proof_passed(job,proof,{"editor_dll_sha256":"c"*64}))
            proof["results"][0]["runtime"]="package"
            self.assertFalse(E.proof_passed(job,proof,identity))
            proof["results"][0]["runtime"]="editor_game"
            proof["results"].pop()
            self.assertFalse(E.proof_passed(job,proof,identity))
class AdmissionTest(unittest.TestCase):
    STABLE="a"*40
    REV="b"*40
    def test_relevant_path_forces_gate_even_without_explicit_flag(self):
        with patch.object(E.subprocess,"check_output",return_value=b"Source/UnwrittenLands/Kestrel/Aero.h\0docs/README.md\0"):
            required,paths=E.admission(self.STABLE,self.REV,explicit=False)
            self.assertTrue(required)
            self.assertEqual(paths,("Source/UnwrittenLands/Kestrel/Aero.h",))
    def test_docs_only_and_explicit(self):
        with patch.object(E.subprocess,"check_output",return_value=b"docs/README.md\0"):
            self.assertEqual(E.admission(self.STABLE,self.REV),(False,()))
            self.assertEqual(E.admission(self.STABLE,self.REV,explicit=True),(True,()))
    def test_preview_is_not_flight_release(self):
        with patch.object(E.subprocess,"check_output") as git:
            self.assertEqual(E.admission(None,None,preview=True,explicit=True),(False,()))
            git.assert_not_called()
    def test_missing_provenance_fails_closed(self):
        with self.assertRaises(RuntimeError):E.admission(None,self.REV)
        with patch.object(E.subprocess,"check_output",side_effect=E.subprocess.CalledProcessError(128,["git","diff"])):
            with self.assertRaises(RuntimeError):E.admission(self.STABLE,self.REV)
    def test_shared_air_and_contact_changes_in_scope(self):
        raw=b"Source/UnwrittenLands/Atmosphere/WorldAir.cpp\0Source/UnwrittenLands/Verdant/Biosphere/DryContact.h\0Config/DefaultInput.ini\0"
        with patch.object(E.subprocess,"check_output",return_value=raw):
            self.assertEqual(len(E.admission(self.STABLE,self.REV)[1]),3)

class MatrixTest(unittest.TestCase):
    def test_collects_independent_failures_until_full_matrix(self):
        with tempfile.TemporaryDirectory() as temp:
            root=pathlib.Path(temp)
            engine=SimpleNamespace(ROOT=root,LOG=root,SRC=root,player_window=Mock(),preflight=Mock(),
                matches_build=lambda data,job:"GENESIS_BUILD Build 4 revision=aaaaaaaa" in data,
                write=lambda path,data:path.write_text(json.dumps(data)),load=lambda path:json.loads(path.read_text()))
            job=dict(id=4,sha="a"*40)
            native=root/"native.log"
            native.write_text("GENESIS_BUILD Build 4 revision=aaaaaaaa\nLogExit: Exiting.\nKESTREL_NATIVE_PROBE FAIL witness")
            names=[]
            def phase(*args,**kwargs):
                names.append(args[2])
                return dict(name=args[2],status="fail",runtime="editor_game",exit=1,log=str(native),token=args[4])
            with patch.object(E,"editor_identity",return_value=(root/"x.uproject",{"hash":"x"})),patch.object(E,"verify_active"),patch.object(E.Q,"phase",side_effect=phase):
                self.assertFalse(E.qualify(job,engine))
            self.assertEqual(names,[n for n,_,_ in E.PLAN])
            proof=engine.load(root/"004-editor-flight-gate.json")
            self.assertEqual(proof["status"],"fail")
            self.assertEqual(len(proof["results"]),len(E.PLAN))
    def test_calm_collision_can_retry_but_no_route_cannot(self):
        with tempfile.TemporaryDirectory() as temp:
            root=pathlib.Path(temp)
            engine=SimpleNamespace(ROOT=root,LOG=root,SRC=root,player_window=Mock(),preflight=Mock(),
                matches_build=lambda data,job:"GENESIS_BUILD Build 4 revision=aaaaaaaa" in data,
                write=lambda path,data:path.write_text(json.dumps(data)),load=lambda path:json.loads(path.read_text()))
            job=dict(id=4,sha="a"*40)
            native=root/"native.log"; alt=root/"alt-editor-alt1.log"
            base="GENESIS_BUILD Build 4 revision=aaaaaaaa\nLogExit: Exiting.\nKESTREL_NATIVE_PROBE FAIL witness"
            native.write_text(base+"\nKESTREL_FLARE selected_route ordinal=0 calm=1 alternatives=3\nKESTREL_FLARE input S\nKESTREL_WING_CONTACT sweep panel=2 actor=Island_0 component=HierarchicalInstancedStaticMeshComponent_42\nKESTREL_FOLD proposal=1 pose_clear=0")
            alt.write_text(base)
            modes=[]
            def phase(*args,**kwargs):
                modes.append(args[3])
                return dict(name=args[2],status="fail",runtime="editor_game",exit=1,log=str(alt if "Alt" in args[3] else native),token=args[4])
            with patch.object(E,"editor_identity",return_value=(root/"x.uproject",{"hash":"x"})),patch.object(E,"verify_active"),patch.object(E.Q,"phase",side_effect=phase),patch.object(E.Q,"retryable_flare_route",return_value=True):
                self.assertFalse(E.qualify(job,engine))
            self.assertIn("-GenesisKestrelProbe=FlareCalm",modes)
            self.assertIn("-GenesisKestrelProbe=FlareAlt1",modes)
            self.assertNotIn("-GenesisKestrelProbe=FlareAlt2",modes)
    def test_editor_exit_one_is_a_genuine_probe_failure(self):
        native="KESTREL_NATIVE_PROBE FAIL witness\nLogExit: Exiting."
        self.assertTrue(E.genuine_native_failure(native,1,True))
        self.assertTrue(E.genuine_native_failure(native,0,True))
        self.assertFalse(E.genuine_native_failure(native,1,False))
        self.assertFalse(E.genuine_native_failure(native+"\nFatal error",1,True))
        self.assertFalse(E.genuine_native_failure("LogExit: Exiting.",1,True))
    def test_ambiguous_identity_stops_immediately(self):
        with tempfile.TemporaryDirectory() as temp:
            root=pathlib.Path(temp)
            engine=SimpleNamespace(ROOT=root,LOG=root,SRC=root,player_window=Mock(),preflight=Mock(),matches_build=lambda *_:False,
                write=lambda path,data:path.write_text(json.dumps(data)),load=lambda path:json.loads(path.read_text()))
            job=dict(id=4,sha="a"*40)
            with patch.object(E,"editor_identity",return_value=(root/"x.uproject",{"hash":"x"})),patch.object(E,"verify_active"),patch.object(E.Q,"phase",return_value=dict(name="KestrelCruise",status="fail",runtime="editor_game",exit=2)) as run:
                with self.assertRaises(RuntimeError):E.qualify(job,engine)
            self.assertEqual(run.call_count,1)
            self.assertEqual(engine.load(root/"004-editor-flight-gate.json")["status"],"blocked")

if __name__=="__main__":unittest.main()
