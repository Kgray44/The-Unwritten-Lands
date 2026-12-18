import sys
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch


@unittest.skipUnless(sys.platform == "win32", "Windows byte lock")
class TestLease(unittest.TestCase):
    def test_busy_receipt_remains_atomic(self):
        import UnrealLease as lease
        host = lease.host
        with TemporaryDirectory() as folder:
            receipt = Path(folder) / "window.json"
            host.write(receipt, {"outcome": "starting"})
            replace = host.os.replace
            failures = [5, 32, 33]
            def transient(src, dst):
                self.assertEqual(host.load(receipt)["outcome"], "starting")
                if failures:
                    raise OSError(0, "busy", str(dst), failures.pop())
                replace(src, dst)
            with patch.object(host.os, "replace", side_effect=transient):
                host.write(receipt, {"outcome": "running"})
            self.assertEqual(host.load(receipt)["outcome"], "running")
            self.assertFalse(receipt.with_suffix(".part").exists())

    def test_receipt_errors_are_bounded(self):
        import UnrealLease as lease
        host = lease.host
        with TemporaryDirectory() as folder:
            receipt = Path(folder) / "window.json"
            host.write(receipt, {"outcome": "starting"})
            for winerror, attempts in ((5, 6), (112, 1)):
                error = OSError(0, "failed", str(receipt), winerror)
                with patch.object(host.os, "replace", side_effect=error) as replace, \
                     patch.object(host.time, "sleep"):
                    with self.assertRaises(OSError):
                        host.write(receipt, {"outcome": "running"})
                    self.assertEqual(replace.call_count, attempts)
                self.assertEqual(host.load(receipt)["outcome"], "starting")
                self.assertEqual(host.load(receipt.with_suffix(".part"))["outcome"], "running")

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

    def test_direct_player_variants(self):
        import UnrealLease as lease
        from types import SimpleNamespace
        with TemporaryDirectory() as folder, patch.object(lease.host,"ROOT",Path(folder)):
            for name,active in (("UnwrittenLands-Win64-Shipping.exe",True),
                                ("UnrealGame-Win64-Development.exe",True),
                                ("UnwrittenLandsEditor.exe",False)):
                with patch.object(lease.host.psutil,"process_iter",return_value=[SimpleNamespace(info={"name":name})]):
                    self.assertEqual(lease.host.playing(review_pid=42),active)

    def test_private_packaged_capture(self):
        import UnrealLease as lease
        from unittest.mock import Mock
        with TemporaryDirectory() as folder, patch.object(lease.host,"ROOT",Path(folder)), \
             patch.object(lease.host.psutil,"process_iter") as inventory:
            game=Mock(pid=43,info={"name":"UnwrittenLands.exe"})
            game.parents.return_value=[Mock(pid=42)]
            flags=["-unattended","-RenderOffscreen","-SaveToUserDir"]
            game.cmdline.return_value=flags+["-UserDir="+str(Path(folder)/"Tests"/"084")]
            inventory.return_value=[game]
            self.assertTrue(lease.host.playing())
            self.assertFalse(lease.host.playing(review_pid=42))
            self.assertTrue(lease.host.playing(review_pid=41))
            player=Mock(pid=44,info=game.info)
            player.parents.return_value=[]
            inventory.return_value=[game,player]
            self.assertTrue(lease.host.playing(review_pid=42))
            inventory.return_value=[game]
            game.cmdline.return_value=flags+["-UserDir="+str(Path(folder)/"Player")]
            self.assertTrue(lease.host.playing(review_pid=42))
            game.cmdline.side_effect=lease.psutil.AccessDenied(43)
            self.assertTrue(lease.host.playing(review_pid=42))
            game.cmdline.side_effect=lease.psutil.NoSuchProcess(43)
            game.is_running.return_value=True
            self.assertTrue(lease.host.playing(review_pid=42))
            game.is_running.return_value=False
            self.assertFalse(lease.host.playing(review_pid=42))
            inventory.return_value=[game,player]
            self.assertTrue(lease.host.playing(review_pid=42))

    def test_only_review_tree_is_exempt(self):
        import UnrealLease as lease
        from unittest.mock import Mock
        def editor(pid, parent=None):
            process=Mock(pid=pid,info={"name":"UnrealEditor.exe"})
            process.cmdline.return_value=["UnwrittenLands.uproject"]
            process.parents.return_value=[] if parent is None else [parent]
            return process
        wrapper=Mock(pid=42)
        direct,wrapped,human=editor(42),editor(43,wrapper),editor(44)
        with TemporaryDirectory() as folder, patch.object(lease.host,"ROOT",Path(folder)), \
             patch.object(lease.host.psutil,"process_iter") as inventory:
            for owned in (direct,wrapped):
                inventory.return_value=[owned]
                self.assertTrue(lease.host.playing())
                self.assertFalse(lease.host.playing(review_pid=42))
                inventory.return_value=[owned,human]
                self.assertTrue(lease.host.playing(review_pid=42))
            human.cmdline.side_effect=lease.psutil.AccessDenied(44)
            self.assertTrue(lease.host.playing(review_pid=42))

    def test_player_during_review(self):
        import UnrealLease as lease
        with TemporaryDirectory() as folder, patch.multiple(
            lease.host, ROOT=Path(folder), LOG=Path(folder)
        ), patch.object(lease,"reserve"), patch.object(lease,"busy",return_value=False), \
             patch.object(lease.host,"playing",return_value=True):
            # Real child with a synthetic process inventory. Only the child's
            # own voluntary exit can release the lease.
            script = """import os, sys, time
from pathlib import Path
sys.path.insert(0,sys.argv[1])
import GenesisPlayer as review
review.ROOT=Path(os.environ['UNWRITTEN_REVIEW_ROOT'])
for i in range(60):
    if review.player_launched():
        assert Path(os.environ['UNWRITTEN_REVIEW_YIELD']).is_file()
        sys.exit(0)
    time.sleep(.1)
sys.exit(2)"""
            plugin=Path(__file__).resolve().parents[1]/"Content"/"Python"
            self.assertEqual(lease.run("core","yield",1<<20,1<<20,
                             [sys.executable,"-B","-c",script,str(plugin)]),75)
            record,=Path(folder).glob("*.json")
            data=lease.host.load(record)
            self.assertEqual((data["outcome"],data["code"],data["childCode"],data["contended"]),
                             ("released",75,0,True))

    def test_contended_and_free(self):
        import UnrealLease as lease
        with TemporaryDirectory() as folder, patch.multiple(
            lease.host, ROOT=Path(folder), LOG=Path(folder)
        ), patch.object(lease, "reserve") as reserve, patch.object(lease, "busy", return_value=False) as busy, \
             patch.object(lease.host, "playing", return_value=False):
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
