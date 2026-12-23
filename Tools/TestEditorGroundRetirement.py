"""Pre-cook ground failure may retire only native-attested receipt-only candidate."""
import hashlib,json,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
import Package as P
class EditorGroundRetire(unittest.TestCase):
    def setUp(self):
        temp=tempfile.TemporaryDirectory();self.addCleanup(temp.cleanup)
        self.root=Path(temp.name).resolve();self.slots=self.root/"Slots";self.slot=self.slots/"11"
        self.slot.mkdir(parents=True);self.logs=self.root/"Evidence";self.logs.mkdir()
        self.active=self.root/"active.json";self.latest=self.root/"latest.json"
        self.job={"id":11,"sha":"a"*40,"editor_ground_gate":True}
        for path in (self.active,self.slot/"receipt.json",self.logs/"011-request.json"):
            path.write_text(json.dumps(self.job))
        self.latest.write_text('{"id":10}')
        self.native=self.logs/"011-GroundContact-dry-editor.log"
        self.native.write_text("GENESIS_BUILD Build 11 revision=aaaaaaaa\nGROUND_WITNESS_SOLE \nLogExit: Exiting.\n")
        self.gate=self.logs/"011-editor-ground-gate.json"
        self.proof={"id":11,"sha":"a"*40,"status":"FAIL","runtime":"editor_game","results":[{"log":str(self.native),"log_sha256":hashlib.sha256(self.native.read_bytes()).hexdigest()}]}
        self.gate.write_text(json.dumps(self.proof))
        for p in (patch.multiple(P,ROOT=self.root,SLOTS=self.slots,LOG=self.logs,ACTIVE=self.active,LATEST=self.latest,D_ONLY=True),patch.object(P,"preflight"),patch.object(P,"playing",return_value=False)):
            p.start();self.addCleanup(p.stop)
    def test_terminal_actual_failure_retires_receipt_only(self):
        self.assertTrue(P.retire_editor_ground_failure(self.job))
        self.assertFalse(self.active.exists());self.assertFalse(self.slot.exists())
        self.assertTrue(self.native.exists());self.assertEqual(P.load(self.latest),{"id":10})
    def test_tampered_or_blocked_evidence_preserves_active(self):
        self.native.write_text("changed")
        self.assertFalse(P.retire_editor_ground_failure(self.job))
        self.proof["status"]="BLOCKED";self.gate.write_text(json.dumps(self.proof))
        self.assertFalse(P.retire_editor_ground_failure(self.job));self.assertTrue(self.active.exists())
    def test_clean_blocked_native_gate_still_holds_release(self):
        self.proof["status"]="BLOCKED"
        self.proof["results"][0].update(exit=0,status="BLOCKED")
        self.assertTrue(P.clean_blocked_native(self.job,self.proof))
        self.gate.write_text(json.dumps(self.proof))
        self.assertFalse(P.retire_editor_ground_failure(self.job))
        self.proof["results"][0]["exit"]=1
        self.assertFalse(P.clean_blocked_native(self.job,self.proof))
        self.proof["results"][0]["exit"]=0
        self.native.write_text("GENESIS_BUILD wrong revision=bbbbbbbb\nLogExit: Exiting.")
        self.assertFalse(P.clean_blocked_native(self.job,self.proof))
    def test_player_or_stage_preserves_everything(self):
        with patch.object(P,"playing",return_value=True):
            self.assertFalse(P.retire_editor_ground_failure(self.job))
        (self.logs/"011-UAT.log").write_text("Keep")
        self.assertFalse(P.retire_editor_ground_failure(self.job));self.assertTrue(self.slot.exists())
if __name__=="__main__":unittest.main()
