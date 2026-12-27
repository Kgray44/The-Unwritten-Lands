"""Isolated lifecycle and stage tests. No production worker or native launch."""
import tempfile
from pathlib import Path
import unittest
from unittest.mock import patch
import io

import FoundryLifecycle as L
import FoundrySchedulerState as S
import FoundryScheduler as Q
import FoundryOperator as O
from TestFoundryScheduler import Fake,routine,record

def lifecycle_fixture(root, token, pipe):
    """A bounded identity/lock witness. Never runs the dispatcher or a stage."""
    with pipe, S.mutex(root, "daemon", wait=0):
        L.enter(root, token, trust=lambda _: None)
        pipe.send(L.identity())
        if not pipe.poll(15):
            raise TimeoutError("No fixture command")
        if pipe.recv() == "lost":
            return  # Deliberately omit finish() so the next observation must be stale.
        if not L.should_stop(root, token):
            raise RuntimeError("Stop was not received")
        L.finish(root, token, clean=True)
        pipe.send("acknowledged")
        if not pipe.poll(15) or pipe.recv() != "exit":
            raise TimeoutError("Exit not confirmed")


class LifecycleTest(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory(dir=str(Path(__file__).resolve().parents[1]))
        self.root=Path(self.tmp.name)/"Coordination"/"Integration"
        for n in ("Pending","Active","Blocked","Archive","Results"):(self.root/n).mkdir(parents=True)
        self.me=dict(pid=123,started=123.25);self.live={};self.spawned=[];self.free=True
        self.fake=Fake();self.fake.root=self.root
        S.register_routine(self.root,routine(),0)
    def tearDown(self):self.tmp.cleanup()
    def probe(self,record):
        return self.live.get((record["pid"],record["started"]),"absent") if record else "absent"
    def spawn(self,root,repo,token):
        self.spawned.append(token);self.live[(self.me["pid"],self.me["started"])]="alive";return self.me
    def start(self,g):
        return L.start(self.root,g,trust=lambda root:Path(self.tmp.name),spawn=self.spawn,probe=self.probe,free=lambda root:self.free)
    def stop(self,g,restart=False):
        return L.stop(self.root,g,restart=restart,probe=self.probe,free=lambda root:self.free)
    def ack(self,r):
        L.enter(self.root,r["token"],me=self.me,trust=lambda root:None)
        return L.status(self.root,probe=self.probe)
    def test_actual_current_pid_start_identity_and_reuse_control(self):
        # Read-only actual current portable test process, never start another.
        me=L.identity()
        self.assertEqual(L.process_state(me),"alive")
        self.assertEqual(L.process_state(dict(me,started=me["started"]-.25)),"absent")
        self.assertEqual(L.process_state(None),"absent")
    def test_start_duplicate_cas_and_actual_ack(self):
        self.assertTrue(L.status(self.root,probe=self.probe)["can_start"])
        r=self.start(0);self.assertEqual(r["effective"],"starting");self.assertNotEqual(r["generation"],0)
        with self.assertRaisesRegex(ValueError,"Stale"):self.start(0)
        with self.assertRaisesRegex(ValueError,"active"):self.start(r["generation"])
        self.assertEqual(len(self.spawned),1)
        with self.assertRaisesRegex(ValueError,"token/PID"):L.enter(self.root,"a"*32,me=self.me,trust=lambda root:None)
        with self.assertRaisesRegex(ValueError,"token/PID"):L.enter(self.root,r["token"],me=dict(pid=123,started=124),trust=lambda root:None)
        self.assertEqual(self.ack(r)["effective"],"running")
    def test_stop_in_flight_ack_and_explicit_restart(self):
        r=self.ack(self.start(0))
        k,row=record(self.root,1);S.admit(self.root,k,row["commit"],"windward")
        # Stop is issued from inside the simulated running stage. No kill or
        # forced failure; the current stage returns and next stage is retained.
        old=self.fake.run
        def during(stage,c,started,attempt):
            self.stop(L.read(self.root)["generation"],restart=True)
            return old(stage,c,started,attempt)
        self.fake.run=during
        st=Q.run_once(self.root,self.fake,lifecycle_token=r["token"])
        self.assertEqual(st,"ready")
        self.assertEqual(self.fake.calls,[("freeze",[k])])
        self.assertEqual(Q.run_once(self.root,self.fake,lifecycle_token=r["token"]),"lifecycle-stop")
        c=next(iter(S.records(self.root,"Claims").values()));self.assertEqual(c["stage"],"prepare")
        L.finish(self.root,r["token"],clean=True,me=self.me)
        r=L.status(self.root,probe=self.probe);self.assertEqual(r["effective"],"stopping");self.assertTrue(r["restart_requires_explicit_start"])
        with self.assertRaises(ValueError):self.start(r["generation"])
        self.live.clear();r=L.status(self.root,probe=self.probe);self.assertEqual(r["effective"],"stopped")
        self.fake.run=old
        resumed=self.ack(self.start(r["generation"]))
        self.assertEqual(Q.run_once(self.root,self.fake,lifecycle_token=resumed["token"]),"ready")
        self.assertEqual([x[0] for x in self.fake.calls],["freeze","prepare"])
        self.assertEqual(len(self.spawned),2)
    def test_real_exit_restart_and_stale_identity(self):
        import multiprocessing
        import psutil
        import FoundryPanelModel as panel

        paused = S.set_control(self.root, "paused", 1)
        ctx = multiprocessing.get_context("spawn")
        children = []

        def spawn(root, repo, token):
            parent, child = ctx.Pipe()
            process = ctx.Process(target=lifecycle_fixture, args=(root, token, child))
            process.start()
            child.close()
            children.append((process, parent))
            return dict(pid=process.pid, started=psutil.Process(process.pid).create_time())

        def start():
            return L.start(self.root, L.read(self.root)["generation"],
                           trust=lambda root: Path(self.tmp.name), spawn=spawn)

        def observe(expected):
            snapshot = panel.read_snapshot(self.root, S, self.root.parent.parent)
            self.assertEqual(snapshot.raw["lifecycle"]["effective"], expected)
            self.assertIn("Worker lifecycle: " + expected, panel.summary(snapshot))
            self.assertEqual(snapshot.raw["control"], paused)

        try:
            for command in ("stop", "lost"):
                request = start()
                process, pipe = children[-1]
                self.assertTrue(pipe.poll(15))
                self.assertEqual(pipe.recv(), request["worker"])
                observe("running")
                self.assertFalse(L.daemon_free(self.root))
                if command == "stop":
                    L.stop(self.root, L.read(self.root)["generation"], restart=True)
                    observe("stop_requested")
                    pipe.send(command)
                    self.assertTrue(pipe.poll(15))
                    self.assertEqual(pipe.recv(), "acknowledged")
                    observe("stopping")
                    with self.assertRaises(ValueError):
                        start()
                    pipe.send("exit")
                else:
                    pipe.send(command)
                process.join(15)
                self.assertEqual(process.exitcode, 0)
                self.assertTrue(L.daemon_free(self.root))
                self.assertEqual(L.process_state(request["worker"]), "absent")
                if command == "lost":
                    observe("stale")
                    with self.assertRaises(ValueError):
                        start()
                    L.stop(self.root, L.read(self.root)["generation"])
                else:
                    self.assertTrue(L.read(self.root)["restart_requires_explicit_start"])
                observe("stopped")
            self.assertEqual(len(children), 2)
            self.assertEqual(S.records(self.root, "Claims"), {})
        finally:
            for process, pipe in children:
                pipe.close()
                process.join(16)
                process.close()

    def test_start_refuses_unmanaged_daemon_and_owned_child(self):
        self.free=False
        with self.assertRaisesRegex(ValueError,"Existing daemon"):self.start(0)
        self.free=True;S.atomic(S.claim_path(self.root,"a"*32),dict(child=self.me))
        self.live[(self.me["pid"],self.me["started"])]="alive"
        with self.assertRaisesRegex(ValueError,"owned child"):self.start(0)
        self.assertFalse(self.spawned)
    def test_stale_process_cannot_be_reported_as_running_or_restarted(self):
        r=self.ack(self.start(0));self.live.clear()
        stale=L.status(self.root,probe=self.probe);self.assertEqual(stale["effective"],"stale")
        with self.assertRaises(ValueError):self.start(stale["generation"])
        self.free=False
        with self.assertRaisesRegex(ValueError,"Daemon"):self.stop(stale["generation"])
        self.free=True
        stopped=self.stop(stale["generation"]);self.assertEqual(stopped["effective"],"stopped")
        self.assertEqual(len(self.spawned),1)
    def test_stop_before_worker_ack_never_dispatches(self):
        r=self.start(0);stop=self.stop(r["generation"])
        self.assertEqual(stop["effective"],"stop_requested")
        self.ack(stop)
        self.assertTrue(L.should_stop(self.root,r["token"]))
        L.finish(self.root,r["token"],clean=True,me=self.me)
        self.assertEqual(L.status(self.root,probe=self.probe)["effective"],"stopping")
    def test_uncertain_identity_refused_and_launch_failure_visible(self):
        r=self.start(0);self.live[(self.me["pid"],self.me["started"])]="unknown"
        self.assertEqual(L.status(self.root,probe=self.probe)["effective"],"unknown")
        with self.assertRaisesRegex(ValueError,"identity uncertain"):self.stop(r["generation"])
        self.live.clear();r=self.stop(r["generation"])
        def failure(*a):raise OSError("simulated no process")
        r=L.start(self.root,r["generation"],trust=lambda root:Path(self.tmp.name),spawn=failure,probe=self.probe,free=lambda root:True)
        self.assertEqual(r["effective"],"stale");self.assertIn("uncertain",r["reason"])
        self.assertFalse(r["can_start"])
    def test_cli_dryrun_and_no_alternate_production_start(self):
        out=io.StringIO();code=O.main(["--root",str(self.root),"--format","json","start-worker","--generation","0"],stream=out)
        self.assertEqual(code,0);self.assertIn("DRY_RUN_NO_MUTATION",out.getvalue());self.assertFalse(L.path(self.root).exists())
        out=io.StringIO();code=O.main(["--root",str(self.root),"--format","json","start-worker","--generation","0","--apply"],stream=out)
        self.assertEqual(code,2);self.assertFalse(L.path(self.root).exists())
        # Operator API accesses the typed mutation; no live process in test.
        with patch.object(S,"start_worker",lambda root,expected_generation:self.start(expected_generation)):
            out=io.StringIO();code=O.main(["--root",str(self.root),"--format","json","start-worker","--generation","0","--apply"],state=S,stream=out)
        self.assertEqual(code,0);self.assertIn("DURABLE_WORKER_LIFECYCLE_RESULT",out.getvalue())
if __name__=="__main__":unittest.main()
