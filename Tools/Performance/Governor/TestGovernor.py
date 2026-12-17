"""Fixtures only. No process, launcher, file, lock or slot operations."""

from dataclasses import replace
from pathlib import Path
from subprocess import TimeoutExpired
import sys
import unittest
from unittest.mock import MagicMock, Mock, patch

if __package__:
    from . import Handoff, ResourceCheck
    from .Pressure import LocalPressure, Window
else:
    import Handoff
    import ResourceCheck
    from Pressure import LocalPressure, Window


class PressureTests(unittest.TestCase):
    def test_boundaries_follow_budget(self):
        policy = LocalPressure()
        self.assertEqual(policy.sample(0, 0, 100), "normal")
        self.assertEqual(policy.sample(1, 75, 100), "warning")
        self.assertEqual(policy.sample(2, 75, 80), "critical")
        self.assertEqual(policy.sample(3, 120, 80), "critical")

    def test_hysteresis_and_staged_recovery(self):
        policy = LocalPressure(recovery_s=3)
        samples = [90, 84, 86, 84, 84, 84, 84, 69, 71, 69, 69, 69, 69]
        self.assertEqual([policy.sample(t, u, 100) for t, u in enumerate(samples)],
                         ["critical"] * 6 + ["warning"] * 6 + ["normal"])

    def test_unknown_and_gaps_break_recovery(self):
        p = LocalPressure(recovery_s=2)
        p.sample(0, 99, 100)
        p.sample(1, 0, 100)
        for used, budget in ((0, None), (-1, 1), (None, 1), (1, 0), (1, float("nan"))):
            self.assertEqual(p.sample(2, used, budget), "unknown")
        self.assertEqual(p.sample(3, 1, 100), "critical")
        self.assertEqual(p.sample(6, 1, 100), "critical")
        self.assertEqual(p.sample(8, 1, 100), "warning")
        with self.assertRaises(ValueError):
            p.sample(7, 1, 100)
        with self.assertRaises(ValueError):
            LocalPressure(warning=.91)

    def test_each_signal_is_an_independent_veto(self):
        quiet = Window(True, False, 0, 0, 0, 100, 99)
        self.assertEqual(quiet.advise()["advisory"], "recheck-with-core")
        self.assertEqual(quiet.advise(running=True)["advisory"], "yield-at-boundary")
        for change in (dict(reserve_ok=False), dict(lease_busy=True), dict(renderers=1),
                       dict(builds=1), dict(workers=1), dict(commit_peak=None),
                       dict(commit_peak=-1), dict(commit_peak=100), dict(commit_available=None)):
            state = replace(quiet, **change)
            self.assertEqual(state.advise()["advisory"], "defer")
            self.assertEqual(state.advise(running=True, pressure="normal")["advisory"],
                             "yield-at-boundary")
        for level in ("unknown", "critical", "warning"):
            self.assertEqual(quiet.advise(pressure=level)["advisory"], "defer")

    def test_unmanaged_and_concurrent_jobs(self):
        kind = ResourceCheck.kind
        for image in ("UnwrittenLands.exe", "UnrealGame.exe", "UnwrittenLands-Win64-Shipping.exe"):
            self.assertEqual(kind(image), "game")
        self.assertEqual(kind("UnrealEditor.exe"), "editor")
        self.assertEqual(kind("ShaderCompileWorker.exe"), "build")
        self.assertEqual(kind("dotnet.exe", ["UnrealBuildTool.dll"]), "build")
        self.assertEqual(kind("python.exe", ["python", "-B", "Tools/Package.py"]), "package")
        self.assertEqual(kind("pythonw.exe", ["python", "Tools/UnrealLease.py"]), "unreallease")
        self.assertIsNone(kind("SomethingElse.exe", ["Tools/UnrealLease.py"]))

    def test_stricter_or_mismatched_guard_refuses(self):
        result = Mock(returncode=0, stdout='{"utc":"t","allowed":true,"floorBytesEach":32212254720,'
                      '"cFreeBytes":33000000000,"dFreeBytes":44000000000,'
                      '"estimatedCBytes":10,"estimatedDBytes":1}')
        with patch.object(ResourceCheck, "run", return_value=result):
            self.assertTrue(ResourceCheck.storage("guard", 10, 1)["allowed"])
            self.assertFalse(ResourceCheck.storage("guard", 11, 1)["allowed"])
            result.returncode = 2
            self.assertFalse(ResourceCheck.storage("guard", 10, 1)["allowed"])


class HandoffTests(unittest.TestCase):
    def phase(self, observations, *, exit_code=0, ticks=3, signal_error=None):
        child = Mock(spec=["wait", "poll", "returncode"], returncode=exit_code)
        child.poll.side_effect = [None] * ticks + [exit_code]
        child.wait.side_effect = TimeoutExpired("mock", 1)
        signal = Mock(side_effect=signal_error)
        renew = Mock()
        with patch.object(Handoff.time, "monotonic", side_effect=range(1000)):
            result = Handoff.wait_for_phase(child, Mock(side_effect=observations), signal, renew)
        self.assertEqual(child.wait.call_count, ticks)
        return result, signal.call_count, renew.call_count

    @unittest.skipUnless(sys.platform == "win32", "Core's lease imports msvcrt")
    def test_managed_and_direct_launch_block_admission_and_interrupt_phase(self):
        with patch.object(sys, "path", [str(Path(__file__).resolve().parents[2]), *sys.path]):
            import UnrealLease as lease
        for marker, image in ((True, None), (False, "UnwrittenLands.exe"), (False, "UnrealGame.exe")):
            root, pending, active = MagicMock(), Mock(), Mock()
            pending.exists.return_value = active.exists.return_value = False
            root.glob.return_value = []
            (root / "last-player-exit").stat.side_effect = FileNotFoundError()
            with patch.multiple(lease.host, ROOT=root, PENDING=pending, ACTIVE=active), \
                 patch.object(lease.host.psutil, "process_iter", return_value=[]) as processes:
                self.assertFalse(lease.busy())
                if marker:
                    root.glob.return_value = ["lease-1-2"]
                else:
                    processes.return_value = [Mock(info={"name": image})]
                self.assertTrue(lease.busy())
                self.assertEqual(self.phase([False, lease.host.playing()]), ((75, True), 1, 0))

    def test_no_false_success_on_lost_signal_or_last_poll_race(self):
        self.assertEqual(self.phase([True], signal_error=PermissionError()), ((75, True), 1, 0))
        self.assertEqual(self.phase([True], ticks=0), ((75, True), 0, 0))
        self.assertEqual(self.phase([PermissionError()]), ((75, True), 1, 0))

    def test_preserve_failure_and_renew_after_yield(self):
        self.assertEqual(self.phase([True], exit_code=3, ticks=65), ((3, True), 1, 1))
        self.assertEqual(self.phase([False] * 66, ticks=65), ((0, False), 0, 1))


if __name__ == "__main__":
    unittest.main()
