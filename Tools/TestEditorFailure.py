"""Guarded retirement of terminal receipt-only compiler failures."""
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import Package as P

class EditorFailure(unittest.TestCase):
    def setUp(self):
        temp=tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root=Path(temp.name).resolve()
        self.slots=self.root/"Slots"
        self.slot=self.slots/"11"
        self.slot.mkdir(parents=True)
        self.logdir=self.root/"Evidence"
        self.logdir.mkdir()
        self.active=self.root/"active.json"
        self.latest=self.root/"latest.json"
        self.job={"id":11,"sha":"e96dc094d1eea4f78cb88be1c0f16262edff0153"}
        for path in (self.active,self.slot/"receipt.json",self.logdir/"011-request.json"):
            path.write_text(json.dumps(self.job),encoding="utf8")
        self.latest.write_text('{"id":10}',encoding="utf8")
        self.log=self.logdir/"011-Editor.log"
        self.log.write_text("file.cpp(88): error C4458: declaration hides class member\nResult: Failed (OtherCompilationError)\n")
        for patcher in (patch.multiple(P,ROOT=self.root,SLOTS=self.slots,LOG=self.logdir,ACTIVE=self.active,LATEST=self.latest,PENDING=self.root/"pending.json"),
                        patch.object(P,"preflight"),patch.object(P,"playing",return_value=False)):
            patcher.start()
            self.addCleanup(patcher.stop)
    def attempt(self,code=6,log=None):
        return P.retire_editor_compile_failure(self.job,P.PhaseFailed(log or self.log,code))
    def test_terminal_known_failure_retires_only_owned_unstaged_slot(self):
        self.assertTrue(self.attempt())
        self.assertFalse(self.active.exists())
        self.assertFalse(self.slot.exists())
        self.assertEqual(P.load(self.latest),{"id":10})
        self.assertEqual(P.load(self.logdir/"011-failed.json"),self.job)
        self.assertTrue(self.log.exists())
        self.assertIn("compiler",P.load(self.logdir/"011-result.json")["result"])
    def test_interrupted_or_unknown_error_preserves_reservation(self):
        self.assertFalse(self.attempt(1))
        self.log.write_text("interrupted after connection closed")
        self.assertFalse(self.attempt())
        self.assertTrue(self.active.exists() and self.slot.exists())
    def test_extra_slot_content_is_never_removed(self):
        marker=self.slot/"other.txt";marker.write_text("keep")
        self.assertFalse(self.attempt())
        self.assertTrue(marker.exists() and self.active.exists())
    def test_busy_user_or_identity_mismatch_is_never_removed(self):
        with patch.object(P,"playing",return_value=True):
            self.assertFalse(self.attempt())
        (self.slot/"receipt.json").write_text('{"id":11,"sha":"other"}')
        self.assertFalse(self.attempt())
        self.assertTrue(self.active.exists() and self.slot.exists())

class CookFailure(EditorFailure):
    def setUp(self):
        super().setUp()
        self.log=self.logdir/"011-UAT.log"
        self.log.write_text("LogCook: Error: missing runtime dependency\nCook failed.\nAutomationTool exiting with ExitCode=25 (Error_UnknownCookFailure)\nBUILD FAILED\n")
    def attempt(self,code=25,log=None):
        return P.retire_unstaged_cook_failure(self.job,P.PhaseFailed(log or self.log,code))
    def test_terminal_known_failure_retires_only_owned_unstaged_slot(self):
        self.assertTrue(self.attempt())
        self.assertFalse(self.active.exists())
        self.assertFalse(self.slot.exists())
        self.assertEqual(P.load(self.latest),{"id":10})
        self.assertEqual(P.load(self.logdir/"011-failed.json"),self.job)
        self.assertTrue(self.log.exists())
        self.assertIn("cook",P.load(self.logdir/"011-result.json")["result"])
    def test_interrupted_or_unknown_error_preserves_reservation(self):
        self.assertFalse(self.attempt(1))
        self.log.write_text("LogCook: Error: missing runtime dependency")
        self.assertFalse(self.attempt())
        self.assertTrue(self.active.exists() and self.slot.exists())
    def test_private_stage_or_verified_evidence_preserved(self):
        marker=self.root/"lantern-private-installed.json";marker.write_text("keep")
        self.assertFalse(self.attempt());marker.unlink()
        (self.logdir/"011-verified.json").write_text("{}")
        self.assertFalse(self.attempt())
        self.assertTrue(self.active.exists() and self.slot.exists())

if __name__=="__main__": unittest.main()
