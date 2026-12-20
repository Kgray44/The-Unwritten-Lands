"""Exercise the private packaged restart boundary without starting Unreal."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch


@unittest.skipUnless(sys.platform == "win32", "Windows worker")
class RiverbankSmoke(unittest.TestCase):
    def setUp(self):
        import Package as worker
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.profile = self.root / "Tests/BookRoute-Riverbank152"
        directory = self.profile / "Saved/SaveGames"
        directory.mkdir(parents=True)
        self.log = self.root / "Evidence/152-RiverbankReturn.log"
        self.log.parent.mkdir()
        self.process = self.log.with_name("152-RiverbankReturnProcess.log")
        self.worker = worker
        self.enterContext(patch.multiple(worker, ROOT=self.root, LOG=self.log.parent))
        self.start = self.enterContext(patch.object(worker, "start_phase"))
        self.args = ["game", "-WaymarkTest", "-SaveToUserDir",
                     f"-UserDir={self.profile}", f"-abslog={self.log}"]
        for i in (1, 2):
            self.save = directory / f"Probe_{i}_{i:032X}.sav"
            self.save.write_bytes(bytes([i]))
        self.marks = worker.riverbank_saves(self.profile)

    def test_first_visit_and_stale_return_refused(self):
        run = self.worker.run_smoke
        with self.assertRaises(RuntimeError):
            run(self.args, self.process)
        for args in (self.args[2:], self.args + ["-UserDir=Player"],
                     self.args[:-1] + [f"-abslog={self.log.parent}/153-RiverbankReturn.log"]):
            with self.assertRaises((ValueError, RuntimeError)):
                run(args, self.process, restoring=self.marks)
        self.log.touch()
        with self.assertRaises(RuntimeError):
            run(self.args, self.process, restoring=self.marks)
        self.log.unlink()
        self.save.write_bytes(b"changed")
        with self.assertRaises(RuntimeError):
            run(self.args, self.process, restoring=self.marks)
        self.start.assert_not_called()

    def test_player_yield_preserves_inputs(self):
        def attempt(*args):
            self.log.write_text("GENESIS_SMOKE YIELD player launch")
            return 75, True
        with patch("Performance.Governor.Handoff.wait_for_phase") as wait:
            def retry(*args):
                if wait.call_count == 1:
                    return attempt()
                self.assertFalse(self.log.exists())
                self.assertEqual(self.worker.riverbank_saves(self.profile), self.marks)
                return 0, False
            wait.side_effect = retry
            with patch.object(self.worker, "player_window"), patch.object(self.worker, "preflight"):
                self.worker.run_smoke(self.args, self.process, restoring=self.marks)
        self.assertEqual(self.start.call_count, 2)
        self.assertEqual(len(list(self.log.parent.glob("*.partial-*"))), 2)
