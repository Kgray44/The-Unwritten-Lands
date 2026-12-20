"""Windows packaging admission, mocked subprocesses only. No real game or slot writes."""
import contextlib
import unittest
from unittest.mock import patch, Mock
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import Package


class Admission(unittest.TestCase):
    def test_player_launch_during_preflight(self):
        events = []
        @contextlib.contextmanager
        def hold(name):
            self.assertEqual(name, "registry")
            events.append("lock")
            try:
                yield
            finally:
                events.append("release")
        def spawn(*args, **kwargs):
            self.assertEqual(events[-1], "lock")
            events.append("spawn")
        with patch.object(Package, "lock", hold), \
             patch.object(Package, "preflight", side_effect=lambda: events.append("storage")), \
             patch.object(Package, "playing", side_effect=[False,True,True,False,False]), \
             patch.object(Package.time, "sleep", side_effect=lambda _: events.append("yield")), \
             patch.object(Package.sp, "Popen", side_effect=spawn):
            Package.start_phase(["mock"], None)
        self.assertEqual(events, ["storage","lock","release","yield","storage","lock","spawn","release"])

    def test_rejected_storage_never_launches(self):
        with patch.object(Package, "playing",return_value=False), \
             patch.object(Package, "preflight",side_effect=RuntimeError("reserve")), \
             patch.object(Package.sp, "Popen") as spawn:
            with self.assertRaisesRegex(RuntimeError, "reserve"):
                Package.start_phase(["mock"], None)
            spawn.assert_not_called()


class SmokeHandoff(unittest.TestCase):
    def setUp(self):
        d = TemporaryDirectory()
        self.addCleanup(d.cleanup)
        root = Path(d.name)
        self.log = root / "Evidence" / "147-Creator.log"
        self.out = root / "Evidence" / "147-CreatorProcess.log"
        self.profile = root / "Tests" / "PlayerProof-Window147"
        self.profile.parent.mkdir()
        self.log.parent.mkdir()
        self.args = ["UnwrittenLands.exe", "-SaveToUserDir", "-unattended", "-RenderOffscreen",
                     f"-UserDir={self.profile}", f"-abslog={self.log}"]
        for key, value in (("ROOT", root), ("LOG", self.log.parent), ("preflight", Mock()), ("player_window", Mock())):
            handle = patch.object(Package, key, value)
            handle.start()
            self.addCleanup(handle.stop)

    def test_player_after_spawn(self):
        signals = []
        def launch(args, out, *, env):
            self.assertIn("-GenesisPackageSmoke", args)
            signal = Path(env["UNWRITTEN_SMOKE_SIGNAL"])
            signals.append(signal)
            child = Mock(pid=701)
            self.profile.mkdir()
            if len(signals) == 1:
                child.poll.side_effect = [None, 75]
                child.wait.side_effect = Package.sp.TimeoutExpired("smoke", 1)
                child.returncode = 75
                self.log.write_text("GENESIS_SMOKE YIELD player launch")
            else:
                self.assertTrue(signals[0].exists())
                self.assertFalse(signal.exists())
                child.poll.return_value = child.returncode = 0
                self.log.write_text("second")
            return child
        with patch.object(Package, "start_phase", side_effect=launch), patch.object(
                Package, "playing", side_effect=[True, False]) as scan:
            Package.run_smoke(self.args, self.out)
            scan.assert_called_with(review_pid=701)
        self.assertEqual(self.log.read_text(), "second")
        self.assertEqual(len(list(self.log.parent.glob("*.partial-*"))), 2)
        self.assertEqual(len(list(self.profile.parent.glob("*.partial-*"))), 1)
        Package.player_window.assert_called_once()

    def test_unacknowledged_failure(self):
        for code in (75, 1):
            child = Mock(pid=701, returncode=code)
            child.poll.return_value = code
            with patch.object(Package, "start_phase", return_value=child), patch.object(
                    Package, "playing", return_value=True), self.assertRaises(RuntimeError):
                Package.run_smoke(self.args, self.out)
        Package.player_window.assert_not_called()

    def test_non_test_profile(self):
        self.args[4] = f"-UserDir={Package.ROOT / 'Player'}"
        with patch.object(Package, "start_phase") as launch, self.assertRaises(RuntimeError):
            Package.run_smoke(self.args, self.out)
        launch.assert_not_called()

    def test_only_private_child_exempt(self):
        proc = SimpleNamespace(info={"name":"UnwrittenLands.exe"}, pid=701, parents=lambda:[],
                               cmdline=lambda:self.args)
        with patch.object(Package.psutil, "process_iter", return_value=[proc]):
            self.assertFalse(Package.playing(review_pid=701))
            self.assertTrue(Package.playing(review_pid=999))
            self.args.remove("-unattended")
            self.assertTrue(Package.playing(review_pid=701))


if __name__ == "__main__":
    unittest.main()
