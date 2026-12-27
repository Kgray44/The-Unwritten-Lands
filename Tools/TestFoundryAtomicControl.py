"""Atomic scheduler-control regressions in disposable D: profiles; no live queue."""
import os
from pathlib import Path
import tempfile
import threading
import time
import unittest
from unittest.mock import patch

import FoundrySchedulerState as S


class AtomicControl(unittest.TestCase):
    def setUp(self):
        self.scratch = tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parents[1])
        self.root = Path(self.scratch.name) / "Coordination" / "Integration"
        self.control = S.directory(self.root) / "Control.json"
        S.atomic(self.control, dict(version=1, generation=11, mode="paused", request=None))

    def tearDown(self):
        self.scratch.cleanup()

    @unittest.skipUnless(os.name == "nt", "Windows sharing behavior")
    def test_resume_waits_for_real_reader(self):
        opened = threading.Event()
        def read():
            with self.control.open("rb") as held:
                self.assertTrue(held.read())
                opened.set()
                time.sleep(.20)
        t = threading.Thread(target=read)
        t.start()
        self.assertTrue(opened.wait(2))
        try:
            result = S.set_control(self.root, "auto", 11)
            self.assertEqual(result, dict(version=1, generation=12, mode="auto", request=None))
            self.assertEqual(S.read_control(self.root), result)
            self.assertEqual(list(self.control.parent.glob("Control.json.*.tmp")), [])
        finally:
            t.join(2)
        self.assertFalse(t.is_alive())

    @unittest.skipUnless(os.name == "nt", "Windows sharing behavior")
    def test_permanent_reader_fails_closed(self):
        before = self.control.read_bytes()
        start = time.monotonic()
        with self.control.open("rb"):
            with self.assertRaises(PermissionError):
                S.set_control(self.root, "auto", 11)
        self.assertLess(time.monotonic() - start, 2.5)
        self.assertEqual(self.control.read_bytes(), before)
        self.assertEqual(list(self.control.parent.glob("Control.json.*.tmp")), [])

    def test_unrelated_io_error_is_not_retried(self):
        before = self.control.read_bytes()
        with patch.object(S.os, "replace", side_effect=OSError("unexpected I/O failure")) as replace:
            with self.assertRaises(OSError):
                S.set_control(self.root, "auto", 11)
            self.assertEqual(replace.call_count, 1)
        self.assertEqual(self.control.read_bytes(), before)
        self.assertEqual(list(self.control.parent.glob("Control.json.*.tmp")), [])


if __name__ == "__main__":
    unittest.main()