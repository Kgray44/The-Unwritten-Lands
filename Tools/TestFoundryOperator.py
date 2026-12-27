import io
import json
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import Mock,patch
import FoundryOperator as op
import FoundryGaming as gate

class Operator(unittest.TestCase):
 def test_dry_run_no_core_or_queue_mutation(self):
  state=Mock()
  with TemporaryDirectory()as d:
   stream=io.StringIO()
   self.assertEqual(op.main(["--root",d,"--format","json","run-now","target","--generation","7"],state,Path(d),stream),0)
   v=json.loads(stream.getvalue());self.assertEqual(v["status"],"DRY_RUN_NO_MUTATION")
   self.assertEqual(v["request"],{"operation":"request_run","expected_generation":7,"target":"target"})
   self.assertEqual(state.mock_calls,[]);self.assertEqual(list(Path(d).iterdir()),[])
 def test_all_controls_exact_delegation_and_no_execution(self):
  with TemporaryDirectory()as d:
   root=Path(d);state=Mock()
   for name in ("set_control","request_run","set_grant","retry","reconcile","admit","register_routine"):
    getattr(state,name).return_value={"status":"ok"}
   cases=[
    (["auto","--generation","3"],"set_control",{"mode":"auto","expected_generation":3}),
    (["manual","--generation","3"],"set_control",{"mode":"manual","expected_generation":3}),
    (["pause","--generation","3"],"set_control",{"mode":"paused","expected_generation":3}),
    (["drain","--generation","3"],"set_control",{"mode":"draining","expected_generation":3}),
    (["resume","--mode","manual","--generation","4"],"set_control",{"mode":"manual","expected_generation":4}),
    (["run-next","--generation","4"],"request_run",{"expected_generation":4,"target":None}),
    (["run-now","sub","--generation","4"],"request_run",{"expected_generation":4,"target":"sub"}),
    (["hold","sub","--revision","9"],"set_grant",{"submission_id":"sub","expected_revision":9,"status":"held"}),
    (["release","sub","--revision","9"],"set_grant",{"submission_id":"sub","expected_revision":9,"status":"ready"}),
    (["cancel","sub","--revision","9"],"set_grant",{"submission_id":"sub","expected_revision":9,"status":"cancelled"}),
    (["skip","sub","--revision","9"],"set_grant",{"submission_id":"sub","expected_revision":9,"status":"skipped"}),
    (["prioritize","sub","--level","2","--revision","9"],"set_grant",{"submission_id":"sub","expected_revision":9,"priority":2}),
    (["deprioritize","sub","--level","-1","--revision","9"],"set_grant",{"submission_id":"sub","expected_revision":9,"priority":-1}),
    (["retry","claim","--attempt","2"],"retry",{"claim_id":"claim","expected_attempt":2}),
    (["reconcile","claim","--attempt","2","--reviewed-no-owned-process"],"reconcile",{"claim_id":"claim","expected_attempt":2,"reviewed_no_owned_process":True}),
    (["admit","sub","a"*40,"routine","--priority","-2"],"admit",{"submission_id":"sub","commit":"a"*40,"routine_id":"routine","priority":-2})]
   for args,name,kwargs in cases:
    state.reset_mock();stream=io.StringIO()
    self.assertEqual(op.main(["--root",d,"--format","json",*args,"--apply"],state,root,stream),0)
    getattr(state,name).assert_called_once_with(root,**kwargs);self.assertEqual(len(state.mock_calls),1)
    v=json.loads(stream.getvalue());self.assertFalse(v["native_launched"]);self.assertFalse(v["publication_authority"])
   file=root/"routine.json";file.write_text('{"id":"fixture"}')
   self.assertEqual(op.main(["--root",d,"register",str(file),"--generation","0","--apply"],state,root,io.StringIO()),0)
   state.register_routine.assert_called_once_with(root,routine={"id":"fixture"},expected_generation=0)
 def test_refusals_and_static_report_escape(self):
  state=Mock();state.set_control.side_effect=ValueError("stale generation")
  state.read_status.return_value={"control":{"mode":"auto","generation":5},"routines":{"version":1,"generation":2,"routines":{}},
      "grants":{"<script>":{"status":"ready","priority":1}},"claims":{},"worker":None,"evaluation":None}
  with TemporaryDirectory()as d:
   root=Path(d);o=io.StringIO()
   self.assertEqual(op.main(["--root",d,"pause","--generation","4","--apply"],state,root,o),2)
   self.assertIn("stale generation",o.getvalue())
   o=io.StringIO();self.assertEqual(op.main(["--root",d,"--format","html","status"],state,root,o),0)
   self.assertNotIn("<script>",o.getvalue());self.assertIn("&lt;script&gt;",o.getvalue())
   o=io.StringIO();self.assertEqual(op.main(["--root",d,"inspect","missing"],state,root,o),2)
   self.assertIn("No exact",o.getvalue())
 def test_gaming_dry_and_atomic_exact(self):
  with TemporaryDirectory()as d:
   root=Path(d);p=root/gate.NAME;state=Mock();o=io.StringIO()
   self.assertEqual(op.main(["gaming","on"],state,root,o),0);self.assertFalse(p.exists())
   self.assertEqual(op.main(["gaming","on","--apply"],state,root,io.StringIO()),0)
   self.assertEqual(p.read_bytes(),gate.MARKER)
   self.assertFalse(gate.set_gaming(root,True)["changed"])
   self.assertTrue(gate.read_status(root)["foundry_owned"])
   if sys.platform=="win32":
    self.assertEqual(op.main(["gaming","off","--apply"],state,root,io.StringIO()),0)
    self.assertFalse(p.exists())
   self.assertEqual(state.mock_calls,[])
 def test_other_owner_never_overwritten_or_removed(self):
  with TemporaryDirectory()as d:
   root=Path(d);p=root/gate.NAME;raw=b'{"owner":"user","reason":"BF6"}';p.write_bytes(raw)
   self.assertEqual(gate.read_status(root)["owner"],"user")
   for enable in (True,False):
    with self.assertRaises(ValueError):gate.set_gaming(root,enable)
    self.assertEqual(p.read_bytes(),raw)
 def test_atomic_no_replace_race(self):
  if sys.platform!="win32":self.skipTest("Windows no-overwrite rename")
  with TemporaryDirectory()as d:
   root=Path(d);p=root/gate.NAME
   def compete(src,dst):
    p.write_bytes(b"external");raise FileExistsError("race")
   with patch.object(gate.os,"rename",side_effect=compete):
    with self.assertRaises(ValueError):gate.set_gaming(root,True)
   self.assertEqual(p.read_bytes(),b"external");self.assertEqual(list(root.iterdir()),[p])
 def test_release_revalidates_held_identity(self):
  if sys.platform!="win32":self.skipTest("Windows exact handle deletion")
  with TemporaryDirectory()as d:
   root=Path(d);p=root/gate.NAME;p.write_bytes(b"external")
   # Simulate stale pre-read: exact held handle must independently refuse.
   with patch.object(gate,"read_status",return_value={"requested":True,"foundry_owned":True}):
    with self.assertRaises(ValueError):gate.set_gaming(root,False)
   self.assertEqual(p.read_bytes(),b"external")
if __name__=="__main__":unittest.main()
