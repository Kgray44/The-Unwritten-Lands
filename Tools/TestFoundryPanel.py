"""F07 pure view and typed operator route checks; never read the real queue."""
import unittest
from pathlib import Path
from types import SimpleNamespace
import tempfile
import FoundryPanelModel as M

K="a"*32; D="b"*32; C="c"*32
def snapshot(mode="manual",gaming=False,claimed=False,uncertain=False,complete=True,request=None,player=False):
    grants={K:dict(id=K,status="held" if claimed else "ready",revision=7,claim=None,priority=0,routine="r")}
    claims={C:dict(id=C,ids=[D if not claimed else K],state="recovery_hold" if uncertain else "failed",stage="test",batch="batch",attempt=4,child=None,uncertain=uncertain,reason="native HOLD")}
    raw=dict(control=dict(generation=9,mode=mode,request=request),routines=dict(generation=3,routines={"r":dict(enabled=True)}),grants=grants,claims=claims,auto_policies={"policies":{}},auto_reviews={},worker=None,evaluation={"reasons":{K:"test blocker"},"selected":[]})
    pending={K:dict(record={"id":K,"project":"Hanami","depends":[]},digest="a"*64),D:dict(record={"id":D,"project":"Artisan","depends":[K]},digest="b"*64)}
    return M.Snapshot(raw,dict(requested=gaming,readable=True,foundry_owned=gaming,reason="gaming" if gaming else "absent"),pending,complete,dict(player=player,busy=False,worker="none",reason="observed"),100.0,())

class Backend:
    def __init__(self):self.calls=[]
    def set_control(self,root,**kw):self.calls.append(("set_control",root,kw));return {"mode":kw["mode"],"generation":10}
    def request_run(self,root,**kw):self.calls.append(("request_run",root,kw));return {"request":{"target":kw["target"]}}
    def set_grant(self,root,**kw):self.calls.append(("set_grant",root,kw));return {"revision":8}
    def retry(self,root,**kw):self.calls.append(("retry",root,kw));return {"attempt":5}
    def reconcile(self,*a,**k):raise AssertionError("no reconcile")
    def admit(self,*a,**k):raise AssertionError("no admission")
    def register_routine(self,*a,**k):raise AssertionError("no registry write")

class PanelTests(unittest.TestCase):
    def test_exact_cas_mapping(self):
        s=snapshot();b=Backend()
        cases=[("pause",None,{"mode":"paused","expected_generation":9}),
               ("run-now",("grant",K),{"target":K,"expected_generation":9}),
               ("prioritize",("grant",K),{"submission_id":K,"expected_revision":7,"priority":2}),
               ("retry",("claim",C),{"claim_id":C,"expected_attempt":4})]
        for name,key,expected in cases:
            a=M.action(s,name,key,level=2);self.assertTrue(a.enabled,a.reason)
            self.assertIn("--apply",a.argv)
            r=M.execute(a,b,root=Path("not-the-queue"),host_root=Path("not-the-host"))
            self.assertEqual(r["status"],"DURABLE_CONTROL_RESULT");self.assertEqual(b.calls[-1][2],expected)
            self.assertFalse(r["native_launched"])
    def test_pause_resume_mode_explicit_and_gaming(self):
        s=snapshot(mode="paused")
        self.assertFalse(M.action(s,"run-next").enabled)
        self.assertFalse(M.action(s,"resume").enabled)
        self.assertEqual(M.action(s,"resume",resume="auto").argv,("resume","--generation","9","--mode","auto","--apply"))
        s=snapshot(gaming=True)
        self.assertFalse(M.action(s,"run-now",("grant",K)).enabled)
        self.assertTrue(M.action(s,"auto").enabled)
        self.assertTrue(M.action(s,"gaming-off").enabled)
        s.gaming["foundry_owned"]=False
        self.assertFalse(M.action(s,"gaming-off").enabled)
        self.assertFalse(M.action(snapshot(player=True),"run-next").enabled)
    def test_pending_and_retry_fences(self):
        self.assertFalse(M.action(snapshot(claimed=True),"cancel",("grant",K)).enabled)
        self.assertFalse(M.action(snapshot(uncertain=True),"retry",("claim",C)).enabled)
        self.assertFalse(M.action(snapshot(request={"target":None}),"run-next").enabled)
        self.assertFalse(M.action(snapshot(complete=False),"cancel",("grant",K)).enabled)
        self.assertFalse(M.action(snapshot(),"skip",("grant",K)).enabled)
        self.assertFalse(M.action(snapshot(),"stop").enabled)
        a=M.action(snapshot(),"cancel",("grant",K));self.assertTrue(a.enabled)
        self.assertIn(D,a.confirm);self.assertIn("NOT RUN",a.confirm)
        self.assertFalse(M.action(snapshot(),"prioritize",("grant",K),level=-2).enabled)
        self.assertFalse(M.action(snapshot(),"run-now",("claim",C)).enabled)
    def test_stale_not_success_and_no_autorun(self):
        class Stale(Backend):
            def set_control(self,root,**kw):raise ValueError("Stale scheduler control generation")
        a=M.action(snapshot(),"pause")
        with self.assertRaisesRegex(ValueError,"Stale"):M.execute(a,Stale(),root=Path("dummy"))
        with self.assertRaises(ValueError):M.execute(M.action(snapshot(),"skip",("grant",K)),Backend())
        self.assertFalse(M.action(snapshot(),"arbitrary-shell").enabled)
    def test_actual_row_and_details(self):
        s=snapshot();rows=M.rows(s)
        self.assertIn(("grant",K),[r.key for r in rows]);self.assertIn(("pending",D),[r.key for r in rows])
        self.assertIn("Hanami",M.detail(s,("grant",K)));self.assertIn("test blocker",M.detail(s,("grant",K)))
        self.assertIn("native HOLD",M.detail(s,("claim",C)))
        self.assertNotIn("completed",M.summary(s).lower())
    def test_readonly_pending_snapshot_uses_backend_and_no_live_disk(self):
        class Fake(Backend):
            ID=__import__("re").compile("[a-f0-9]{32}")
            def read_status(self,root):return snapshot().raw
            def pending(self,root,key):return {"id":key,"project":"test","depends":[]},"a"*64
        with tempfile.TemporaryDirectory()as d:
            root=Path(d);(root/"Pending").mkdir();(root/"Pending"/(K+".json")).write_text("{}")
            pending,complete,warnings=M.pending_metadata(root,Fake())
            self.assertTrue(complete);self.assertEqual(pending[K]["record"]["project"],"test")
            self.assertFalse(warnings)
    def test_read_snapshot_no_native_no_mutation(self):
        class Fake(Backend):
            ID=__import__("re").compile("[a-f0-9]{32}")
            def read_status(self,root):return snapshot().raw
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);b=Fake()
            s=M.read_snapshot(root,b,host_root=root,clock=lambda:100.0,
                              observer=lambda *_:{"player":False,"busy":False,"worker":"none"})
            self.assertEqual(b.calls,[])
            self.assertEqual(list(root.iterdir()),[])
            self.assertEqual(s.observed_at,100.0)
            self.assertFalse(s.gaming["requested"])
    def test_standing_policy_and_mode_request(self):
        s=snapshot()
        s.raw["grants"][K].update(admitted_by="standing_policy",policy_id="policy")
        s.raw["auto_policies"]["policies"]["policy"]={"enabled":False,"routine":"r"}
        self.assertFalse(M.action(s,"run-now",("grant",K)).enabled)
        s.raw["auto_policies"]["policies"]["policy"]["enabled"]=True
        self.assertTrue(M.action(s,"run-now",("grant",K)).enabled)
        self.assertFalse(M.action(snapshot(mode="draining"),"run-now",("grant",K)).enabled)
    def test_worker_lifecycle_separate_generation_and_explicit_restart(self):
        class Life(Backend):
            def start_worker(self,root,**kw):self.calls.append(("start",root,kw));return {"effective":"starting","generation":42}
            def stop_worker(self,root,**kw):self.calls.append(("stop",root,kw));return {"effective":"stop_requested","generation":42}
            def restart_worker(self,root,**kw):self.calls.append(("restart",root,kw));return {"effective":"stop_requested","generation":42,"restart_requires_explicit_start":True}
        s=snapshot();b=Life()
        for state,can_start,can_stop,name in (("stopped",True,False,"start"),("running",False,True,"stop"),("running",False,True,"restart")):
            s.raw["lifecycle"]=dict(effective=state,generation=41,can_start=can_start,can_stop=can_stop,restart_requires_explicit_start=False)
            a=M.action(s,name)
            self.assertTrue(a.enabled,a.reason)
            self.assertEqual(a.argv,(name+"-worker","--generation","41","--apply"))
            self.assertTrue(a.confirm)
            r=M.execute(a,b,root=Path("not-the-queue"),host_root=Path("not-the-host"))
            self.assertEqual(r["status"],"DURABLE_WORKER_LIFECYCLE_RESULT")
            self.assertEqual(b.calls[-1][2],{"expected_generation":41})
            self.assertFalse(r["native_launched"])
            self.assertIn("not", M.response_message(r).lower())
        self.assertEqual(len(b.calls),3)
        s.raw["lifecycle"]=dict(effective="stop_requested",generation=42,can_start=False,can_stop=True,restart_requires_explicit_start=True)
        self.assertFalse(M.action(s,"start").enabled)
        self.assertFalse(M.action(s,"restart").enabled)
        self.assertIn("explicit",M.lifecycle_summary(s).lower())
        s.raw["lifecycle"].update(effective="stopped",can_start=True,can_stop=False,generation=43)
        self.assertTrue(M.action(s,"start").enabled)
        self.assertIn("explicit",M.lifecycle_summary(s).lower())

    def test_lifecycle_stale_unknown_and_backend_refusal(self):
        s=snapshot()
        self.assertFalse(M.action(s,"start").enabled)
        for effective in ("unknown","starting","stopping","stale"):
            s.raw["lifecycle"]=dict(effective=effective,can_start=False,can_stop=effective in ("starting","stale"),generation=45,reason="actual reason")
            self.assertFalse(M.action(s,"start").enabled)
            self.assertFalse(M.action(s,"restart").enabled)
            self.assertIn("actual reason",M.lifecycle_summary(s))
            self.assertIn(effective,M.lifecycle_summary(s))
        self.assertTrue(M.action(s,"stop").enabled)
        class Held(Backend):
            def start_worker(self,*a,**k):raise AssertionError("no start")
            def restart_worker(self,*a,**k):raise AssertionError("no restart")
            def stop_worker(self,root,**kw):raise ValueError("Stale lifecycle generation")
        with self.assertRaisesRegex(ValueError,"Stale"):M.execute(M.action(s,"stop"),Held(),root=Path("dummy"))
        s.raw["lifecycle"].update(generation=True)
        self.assertFalse(M.action(s,"stop").enabled)

    def test_visual_import_only_explicit_launch(self):
        import ast
        source=Path(__file__).with_name("FoundryPanel.py").read_text(encoding="utf-8-sig")
        tree=ast.parse(source)
        self.assertFalse(any(isinstance(n,(ast.Import,ast.ImportFrom)) and "tkinter" in ast.unparse(n)
                             for n in tree.body))
        self.assertIn('if not a.launch:',source)
        self.assertNotIn("subprocess",source)
        self.assertNotIn("webbrowser",source)
        self.assertIn("Operator.ROOT",source)
        self.assertIn("max_workers=1",source)
        self.assertIn("STALE",source)
        self.assertIn("request/state only; no native launch",source)
if __name__=="__main__":unittest.main()
