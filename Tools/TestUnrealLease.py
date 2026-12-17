import sys
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch


@unittest.skipUnless(sys.platform == "win32", "Windows byte lock")
class TestLease(unittest.TestCase):
    def test_switch_between_player_modes(self):
        import UnrealLease as lease
        with TemporaryDirectory() as folder, patch.object(lease.host, "ROOT", Path(folder)), \
             patch.object(lease.host.psutil, "process_iter", return_value=[]):
            clock = Path(folder) / "last-player-exit"
            self.assertFalse(lease.host.playing())
            clock.touch()
            for age in (-.0001,0.,29.99):
                with patch.object(lease.host.time, "time", return_value=clock.stat().st_mtime+age):
                    self.assertTrue(lease.host.playing())
            with patch.object(lease.host.time, "time", return_value=clock.stat().st_mtime+31):
                self.assertFalse(lease.host.playing())
                (Path(folder) / "lease-29-1234").touch()
                self.assertTrue(lease.host.playing())

    def test_contended_and_free(self):
        import UnrealLease as lease
        with TemporaryDirectory() as folder, patch.multiple(
            lease.host, ROOT=Path(folder), LOG=Path(folder)
        ), patch.object(lease, "reserve") as reserve, patch.object(lease, "busy", return_value=False) as busy:
            def run(role="core"):
                return lease.run(role, "fixture", 1 << 20, 1 << 20,
                                 [sys.executable, "-B", "-c",
                                  "import os, sys; assert os.environ['UNWRITTEN_REVIEW_ROOT']==sys.argv[1]; raise SystemExit(3)",
                                  folder])
            for lock in ("worker", "registry"):
                with lease.host.lock(lock):
                    for role in ("core", "optimization"):
                        self.assertEqual(run(role), 75)
            busy.return_value = True
            self.assertEqual(run(), 75)
            self.assertFalse(list(Path(folder).glob("*.json")))
            busy.return_value = False
            self.assertEqual(run("optimization"), 3)
            record, = Path(folder).glob("*.json")
            self.assertEqual(lease.host.load(record)["code"], 3)
            self.assertEqual(lease.host.load(record)["owner"], "optimization")
            with lease.host.lock("worker"), lease.host.lock("registry"):
                self.assertEqual(reserve.call_count, 6)
