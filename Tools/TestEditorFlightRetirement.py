"""Exercise exact terminal early flight retirement using disposable fixture only."""
import json
import tempfile
from pathlib import Path
import unittest
from unittest.mock import patch
import Package as P

class Retirement(unittest.TestCase):
    def setUp(self):
        temp=tempfile.TemporaryDirectory();self.addCleanup(temp.cleanup)
        self.root=Path(temp.name).resolve()
        self.slots=self.root/"Slots";self.slot=self.slots/"11";self.slot.mkdir(parents=True)
        self.log=self.root/"Evidence";self.log.mkdir()
        self.active=self.root/"active.json";self.latest=self.root/"latest.json"
        self.job={"id":11,"sha":"a"*40,"editor_flight_gate":True}
        for path in (self.active,self.slot/"receipt.json",self.log/"011-request.json"):path.write_text(json.dumps(self.job))
        self.latest.write_text('{"id":10}')
        self.native=self.log/"011-KestrelLivingSwoop-1-editor.log"
        self.native.write_text("GENESIS_BUILD Build 11 revision=aaaaaaaa\nLogExit: Exiting.")
        self.proof={"id":11,"sha":self.job["sha"],"runtime":"editor_game","status":"fail","results":[
            {"name":"KestrelLivingSwoop","status":"fail","runtime":"editor_game","exit":0,"log":str(self.native)},
            {"name":"KestrelLivingStallBank","status":"pass","runtime":"editor_game","exit":0}]}
        self.gate=self.log/"011-editor-flight-gate.json";self.gate.write_text(json.dumps(self.proof))
        for m in (patch.multiple(P,ROOT=self.root,SLOTS=self.slots,LOG=self.log,ACTIVE=self.active,LATEST=self.latest,PENDING=self.root/"pending.json",D_ONLY=True),
                  patch.object(P,"preflight"),patch.object(P,"playing",return_value=False)):
            m.start();self.addCleanup(m.stop)
    def test_retires_only_owned_empty_slot_preserving_matrix(self):
        self.assertTrue(P.retire_editor_flight_failure(self.job))
        self.assertFalse(self.active.exists())
        self.assertFalse(self.slot.exists())
        self.assertTrue(self.gate.exists() and self.native.exists())
        self.assertEqual(P.load(self.latest),{"id":10})
        self.assertEqual(P.load(self.log/"011-result.json")["failed_probe"],"KestrelLivingSwoop")
    def test_mismatched_native_or_staged_files_refuses(self):
        self.native.write_text("wrong revision")
        self.assertFalse(P.retire_editor_flight_failure(self.job))
        self.native.write_text("GENESIS_BUILD Build 11 revision=aaaaaaaa")
        (self.slot/"Windows").mkdir()
        self.assertFalse(P.retire_editor_flight_failure(self.job))
        self.assertTrue(self.active.exists() and self.slot.exists())
    def test_player_priority_preserves_slot(self):
        with patch.object(P,"playing",return_value=True):
            self.assertFalse(P.retire_editor_flight_failure(self.job))
        self.assertTrue(self.active.exists())

if __name__=="__main__":unittest.main()
