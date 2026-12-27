"""Real state-adapter integration; no dispatcher/native; temporary queue only."""
import io
import json
from pathlib import Path
import unittest
from tempfile import TemporaryDirectory
import FoundryOperator as op
try:
 import FoundrySchedulerState as state
except ModuleNotFoundError:
 state=None

@unittest.skipIf(state is None,"requires combined operator + scheduler state source")
class StateAdapter(unittest.TestCase):
 def test_real_state_controls_and_no_dispatch(self):
  with TemporaryDirectory()as d:
   host=Path(d);root=host/"Coordination/Integration";root.mkdir(parents=True)
   def run(*args,expected=0):
    out=io.StringIO();code=op.main(["--root",str(root),"--format","json",*args],state,host,out)
    self.assertEqual(code,expected,out.getvalue());return json.loads(out.getvalue())
   initial=run("status")
   self.assertEqual(initial["scheduler"]["control"]["mode"],"manual")
   self.assertFalse((root/"Scheduler").exists())
   routine={"id":"fixture","baseline":"a"*40,"profile":"default","assets":[],"cases":["Material"],
            "max_batch":4,"enabled":True,"compatibility":"fixture"}
   f=host/"routine.json";f.write_text(json.dumps(routine))
   run("register",str(f),"--generation","0","--apply")
   status=run("status")["scheduler"]
   self.assertEqual(status["control"]["mode"],"auto")
   self.assertEqual(status["routines"]["generation"],1)
   self.assertIn("fixture",run("inspect","fixture")["records"]["routines"]["id"])
   key="1"*32;commit="b"*40
   (root/"Pending").mkdir();row={"id":key,"repository":"Kgray44/The-Unwritten-Lands","sample":False,
        "status":"pending","base":"a"*40,"commit":commit,"profile":"default","compatibility":"fixture",
        "depends":[],"tests":["Material"],"assets":[],"files":["Tools/Example.py"]}
   (root/"Pending"/(key+".json")).write_text(json.dumps(row))
   run("admit",key,commit,"fixture","--apply")
   self.assertEqual(run("inspect",key)["records"]["grants"]["status"],"ready")
   run("hold",key,"--revision","1","--apply")
   run("prioritize",key,"--level","2","--revision","1","--apply",expected=2)
   self.assertEqual(run("inspect",key)["records"]["grants"]["status"],"held")
   run("prioritize",key,"--level","2","--revision","2","--apply")
   run("release",key,"--revision","3","--apply")
   run("run-now",key,"--generation","1","--apply")
   status=run("status")["scheduler"]
   self.assertEqual(status["control"]["request"]["target"],key)
   self.assertFalse(status["claims"]);self.assertIsNone(status["worker"])
   run("pause","--generation","1","--apply",expected=2)
   run("pause","--generation","2","--apply")
   self.assertEqual(run("status")["scheduler"]["control"]["mode"],"paused")
   run("reconcile","2"*32,"--attempt","1","--apply",expected=2)
   self.assertEqual(run("history")["claims"],{})
   self.assertFalse((host/"gaming-mode.gate").exists())
if __name__=="__main__":unittest.main()
