"""Small synthetic filesystem and worker-scope tests; no Unreal or private assets."""
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch,Mock
import DiagnosticSnapshot as D
import LanternPrivate as L
import Package as P

JOB={"id":366,"sha":"a"*40,"build_identity":True,"diagnostic":"living ground"}
class DiagnosticTests(unittest.TestCase):
    def setUp(self):
        # Temporary files remain on the D build workspace even if TMP is C.
        self.tmp=tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parent)
        self.root=Path(self.tmp.name).resolve();self.canonical=self.root/"Source";self.canonical.mkdir()
        (self.canonical/"unexpected.cpp").write_text("preserve stale native diagnostic")
        (self.root/"snapshot.index").write_text("canonical identity")
        (self.root/"lantern-private-installed.json").write_text("canonical ledger")
    def tearDown(self):self.tmp.cleanup()
    def allocate(self,**kw):
        return D.allocate(self.root,JOB,"living-ground",worker_owned=True,d_only=True,**kw)
    def test_fresh_isolated_revision_key_and_preserve_prior(self):
        one=self.allocate();(one.source/"unique.cpp").write_text("never delete")
        two=self.allocate()
        self.assertNotEqual(one.path,two.path)
        self.assertTrue(two.path.name.startswith("living-ground-aaaaaaaaaaaa-366-"))
        self.assertEqual(one.validate(JOB)["sha"],JOB["sha"])
        self.assertEqual((one.source/"unique.cpp").read_text(),"never delete")
        self.assertEqual((self.canonical/"unexpected.cpp").read_text(),"preserve stale native diagnostic")
        self.assertEqual((self.root/"snapshot.index").read_text(),"canonical identity")
        self.assertEqual((self.root/"lantern-private-installed.json").read_text(),"canonical ledger")
        self.assertNotEqual(two.index,self.root/"snapshot.index")
        self.assertNotEqual(two.ledger,self.root/"lantern-private-installed.json")
    def test_only_retired_empty_exact_can_reuse(self):
        one=self.allocate()
        with self.assertRaises(RuntimeError):self.allocate(reuse=one.path)
        with self.assertRaises(RuntimeError):D.retire(one,JOB,worker_owned=True,terminal_verified=False)
        D.retire(one,JOB,worker_owned=True,terminal_verified=True)
        with self.assertRaises(RuntimeError):D.allocate(self.root,{**JOB,"diagnostic":"wrong"},"living-ground",worker_owned=True,d_only=True,reuse=one.path)
        self.assertEqual(self.allocate(reuse=one.path).path,one.path)
        (one.source/"unique.cpp").write_text("retain")
        D.retire(one,JOB,worker_owned=True,terminal_verified=True)
        with self.assertRaises(RuntimeError):self.allocate(reuse=one.path)
        self.assertEqual((one.source/"unique.cpp").read_text(),"retain")
    def test_corrupt_receipt_reparse_and_outside_paths_fail_closed(self):
        w=self.allocate();w.receipt.write_text("{invalid")
        with self.assertRaises(ValueError):w.validate(JOB)
        with self.assertRaises(RuntimeError):self.allocate(reuse=self.canonical)
        with self.assertRaises(ValueError):D.allocate(self.root,JOB,"../evil",worker_owned=True,d_only=True)
        with self.assertRaises(RuntimeError):D.allocate(self.root,JOB,"living-ground",worker_owned=False,d_only=True)
        with self.assertRaises(RuntimeError):D.allocate(self.root,JOB,"living-ground",worker_owned=True,d_only=False)
        with self.assertRaises(ValueError):D.allocate(self.root,{**JOB,"sha":"a"*12},"living-ground",worker_owned=True,d_only=True)
        with self.assertRaises(ValueError):D.allocate(self.root,{**JOB,"id":True},"living-ground",worker_owned=True,d_only=True)
        # A hard link cannot serve as managed ownership/receipt evidence.
        w2=self.allocate();hard=w2.path/"other.json";os.link(w2.receipt,hard)
        with self.assertRaises(RuntimeError):w2.validate(JOB)
    def test_private_ledger_routes_without_reading_private_asset(self):
        w=self.allocate()
        self.assertEqual(L._asset_ledger(self.root,w.source,None),w.ledger)
        self.assertEqual(L._asset_ledger(self.root,w.source,w.ledger),w.ledger)
        self.assertEqual(L._asset_ledger(self.root,self.canonical,None),self.root/"lantern-private-installed.json")
        with self.assertRaises(RuntimeError):L._asset_ledger(self.root,w.source,self.root/"lantern-private-installed.json")
        with self.assertRaises(RuntimeError):L._asset_ledger(self.root,self.canonical,w.ledger)
    def test_context_requires_worker_and_restores_original_even_after_error(self):
        slot=self.root/"Slots"/"366";slot.mkdir(parents=True)
        evidence=self.root/"Evidence";evidence.mkdir()
        active=self.root/"active.json";latest=self.root/"latest.json"
        for p,data in [(slot/"receipt.json",JOB),(evidence/"366-request.json",JOB),(active,JOB),(latest,{"id":271})]:
            p.write_text(json.dumps(data))
        with patch.multiple(P,ROOT=self.root,SRC=self.canonical,LOG=evidence,SLOTS=slot.parent,ACTIVE=active,LATEST=latest,D_ONLY=True),patch.object(P,"preflight"),patch.object(P,"player_window"),patch.object(P.psutil,"process_iter",return_value=[]):
            with self.assertRaises(RuntimeError):
                with P.diagnostic_workspace(JOB,"living-ground"):pass
            with P.lock("worker"):
                with self.assertRaisesRegex(RuntimeError,"synthetic stop"):
                    with P.diagnostic_workspace(JOB,"living-ground") as w:
                        self.assertEqual(P.SRC,w.source);P.validate_snapshot_owner(JOB)
                        with self.assertRaises(RuntimeError):P.validate_snapshot_owner({**JOB,"sha":"b"*40})
                        with self.assertRaises(RuntimeError):
                            with P.diagnostic_workspace(JOB,"second"):pass
                        raise RuntimeError("synthetic stop")
                self.assertEqual(P.SRC,self.canonical)
                self.assertEqual(w.validate(JOB)["status"],"active")
                with P.diagnostic_workspace(JOB,"fresh") as other:
                    with patch.object(P.psutil,"process_iter",return_value=[Mock(info={"name":"UnrealEditor.exe"})]):
                        with self.assertRaises(RuntimeError):P.retire_diagnostic_workspace(other,JOB,terminal_verified=True)
                    game=evidence/"366-Game.log";game.write_text("not an editor-only receipt")
                    with self.assertRaises(RuntimeError):P.retire_diagnostic_workspace(other,JOB,terminal_verified=True)
                    game.unlink() # owned synthetic fixture only
                    P.retire_diagnostic_workspace(other,JOB,terminal_verified=True)
                    self.assertEqual(other.validate(JOB,status="retired")["status"],"retired")
                self.assertEqual(P.SRC,self.canonical)
            self.assertFalse(P.worker_owned())

    def test_snapshot_guard_and_index_are_not_weakened(self):
        slot=self.root/"Slots"/"366";slot.mkdir(parents=True)
        evidence=self.root/"Evidence";evidence.mkdir();active=self.root/"active.json";latest=self.root/"latest.json"
        for p,data in [(slot/"receipt.json",JOB),(evidence/"366-request.json",JOB),(active,JOB),(latest,{"id":271})]:
            p.write_text(json.dumps(data))
        def output(args,**_):
            if args[1]=="ls-tree":return b"Source/Expected.cpp\0"
            if args[1]=="ls-files":return "Source/Expected.cpp\0"
            if args[1]=="lfs":return ""
            raise AssertionError(args)
        with patch.multiple(P,ROOT=self.root,SRC=self.canonical,LOG=evidence,SLOTS=slot.parent,ACTIVE=active,LATEST=latest,D_ONLY=True),patch.object(P,"preflight"),patch.object(P,"player_window"),patch.object(P.sp,"check_output",side_effect=output),patch.object(P.sp,"run",return_value=Mock(returncode=1)) as git,patch("SnapshotIncremental.checkout") as checkout,patch.object(L,"cleanup") as cleanup:
            with P.lock("worker"):
                with P.diagnostic_workspace(JOB,"living-ground") as w:
                    (w.source/"Source").mkdir()
                    ghost=w.source/"Source"/"Unexpected.cpp";ghost.write_text("preserve")
                    with self.assertRaisesRegex(RuntimeError,"Untracked snapshot input"):P.snapshot(JOB)
                    self.assertTrue(ghost.is_file());checkout.assert_not_called();cleanup.assert_not_called()
                    self.assertFalse(any(call.args[0][:2]==["git","read-tree"] for call in git.call_args_list))
                    proof=list(evidence.glob("366-snapshot-admission-*.json"));self.assertEqual(len(proof),1)
                    self.assertEqual(json.loads(proof[0].read_text())["unexpected"][0]["path"],str(ghost))
                with P.diagnostic_workspace(JOB,"fresh") as w:
                    P.snapshot(JOB)
                    args,kwargs=checkout.call_args
                    self.assertEqual(args[0],w.source);self.assertEqual(args[1]["GIT_INDEX_FILE"],str(w.index))
                    self.assertTrue((w.source/"Intermediate"/"GenesisBuild.h").is_file())
                    cleanup.assert_not_called()
                    self.assertTrue(any(call.args[0][:2]==["git","read-tree"] and call.kwargs["env"]["GIT_INDEX_FILE"]==str(w.index) for call in git.call_args_list))
                self.assertTrue((self.canonical/"unexpected.cpp").is_file())

if __name__=="__main__":unittest.main()
