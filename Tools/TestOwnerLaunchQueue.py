"""No game/UE/compiler launch. The lock scheduler is exercised with an isolated fake clock."""
from contextlib import contextmanager
from pathlib import Path
import sys
import unittest

# Tracked as Tools/TestOwnerLaunchQueue.py, can also run in the isolated export.
sys.path.insert(0, str(Path(__file__).parent))
import OwnerLaunchQueue as q


class Clock:
    t=0
    def now(self): return self.t
    def sleep(self, dt): self.t += dt


class Locks:
    def __init__(self, unavailable_until=0):
        self.clock=Clock()
        self.held=set()
        self.unavailable_until=unavailable_until
        self.history=[]

    @contextmanager
    def raw(self,name):
        if name in self.held or (name=="worker" and self.clock.t<self.unavailable_until):
            raise PermissionError(name)
        self.held.add(name)
        self.history.append(("enter",name,self.clock.t))
        try: yield
        finally:
            self.history.append(("exit",name,self.clock.t))
            self.held.remove(name)

    def waiting(self, blocker=lambda:None, emit=lambda _:None):
        return q.wait_for_worker(self.raw,lambda:self.raw("worker"),blocker,
                                 now=self.clock.now,sleep=self.clock.sleep,emit=emit)


class QueueTests(unittest.TestCase):
    def test_background_admission_yields_only_when_owner_reserved(self):
        f=Locks()
        q.background_checkpoint(f.raw,lambda:False)
        with f.raw(q.REQUEST_LOCK):
            with self.assertRaises(q.OwnerPriorityYield):
                q.background_checkpoint(f.raw,lambda:False)
            # Existing durable canonical work must never be silently dropped.
            q.background_checkpoint(f.raw,lambda:True)
        q.background_checkpoint(f.raw,lambda:False)
        self.assertFalse(f.held)

    def test_owner_waits_for_existing_phase_and_keeps_worker_until_exit(self):
        f=Locks(20)
        status=[]
        # Model an active compile. No kill or interruption API exists in queue.
        with f.waiting(emit=status.append):
            self.assertEqual(f.clock.t,20)
            self.assertEqual(f.held,{q.REQUEST_LOCK,"worker"})
            self.assertTrue(q.requested(f.raw))
            with self.assertRaises(PermissionError):
                with f.raw("worker"): pass
        self.assertFalse(f.held)
        self.assertTrue(any("queued (0s)" in s for s in status))
        self.assertTrue(any("queued (16s)" in s for s in status))
        self.assertTrue("slot ready" in status[-1])

    def test_canonical_protection_releases_worker_between_polls(self):
        f=Locks()
        def blocker(): return "protected package" if f.clock.t<6 else None
        with f.waiting(blocker):
            self.assertEqual(f.clock.t,6)
            self.assertTrue("worker" in f.held)
        self.assertEqual([x[2] for x in f.history if x[:2]==("exit","worker")],[0,2,4,6])
        self.assertFalse(f.held)

    def test_timeout_duplicate_and_failure_release(self):
        f=Locks(10_000)
        with self.assertRaisesRegex(RuntimeError,"15 minutes"):
            with f.waiting(): self.fail("never admit")
        self.assertEqual(f.clock.t,900)
        self.assertFalse(f.held)
        f=Locks()
        with f.raw(q.REQUEST_LOCK):
            with self.assertRaisesRegex(RuntimeError,"already queued"):
                with f.waiting(): self.fail("duplicate cannot admit")
        with self.assertRaisesRegex(ValueError,"fixture failure"):
            with f.waiting(): raise ValueError("fixture failure")
        self.assertFalse(f.held)
        with f.waiting(): pass

    @unittest.skipUnless(sys.platform=="win32","actual Windows byte lock")
    def test_actual_windows_os_lock_contention_and_release(self):
        import msvcrt
        import tempfile
        with tempfile.TemporaryDirectory(dir=Path(__file__).parent) as folder:
            @contextmanager
            def raw(name):
                with (Path(folder)/(name+".lock")).open("a+b") as f:
                    f.seek(0)
                    msvcrt.locking(f.fileno(),msvcrt.LK_NBLCK,1)
                    try: yield
                    finally:
                        f.seek(0)
                        msvcrt.locking(f.fileno(),msvcrt.LK_UNLCK,1)
            with raw(q.REQUEST_LOCK):
                self.assertTrue(q.requested(raw))
                with self.assertRaises(q.OwnerPriorityYield):
                    q.background_checkpoint(raw,lambda:False)
            # File remains, but there is no request. No stale marker.
            self.assertTrue((Path(folder)/(q.REQUEST_LOCK+".lock")).exists())
            self.assertFalse(q.requested(raw))

    def test_source_integration_contract(self):
        root=Path(__file__).parent
        package=(root/"Package.py").read_text(encoding="utf-8")
        path=root/"WildwoodStudio/PlayHanamiResearchPreview03.py"
        if not path.exists():path=root/"PlayHanamiResearchPreview03.py"
        owner=path.read_text(encoding="utf-8")
        self.assertIn('msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)',package)
        self.assertIn('def lock(name, *, owner_priority=False)',package)
        self.assertEqual(package.count('OwnerLaunchQueue.background_checkpoint(_byte_lock, canonical_package_pending)'),2)
        phase=package.split('def start_phase(',1)[1].split('class PhaseFailed',1)[0]
        self.assertLess(phase.index('background_checkpoint'),phase.index('sp.Popen('))
        self.assertNotIn('OwnerLaunchQueue',package.split('def playing(',1)[1].split('\ndef ',1)[0])
        self.assertIn("if a.launch else Worker.lock('worker')",owner)
        self.assertIn("with slot:",owner)
        self.assertIn("idle();Worker.preflight();req(inspect(a)==(o,decision,manifest)",owner)
        self.assertIn("ec=proc.wait();after=retained()",owner)
        self.assertIn("req(ec==0 and before==after",owner)


if __name__=="__main__": unittest.main()
