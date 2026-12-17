"""Fast checks with no editor, compiler, LFS or private evidence dependency."""
import contextlib
import io
from pathlib import Path
import tempfile
import unittest

from . import Replay


class DischargeTest(unittest.TestCase):
    def test_reviewed_dependencies(self):
        for name, key in Replay.SHARED.items():
            original = Replay.read(Replay.ROOT/Replay.SOURCE/name, key)
            self.assertEqual(Replay.validate(original.replace(b"\n", b"\r\n"), key), original)
            with self.assertRaises(ValueError):
                Replay.validate(original+b" ", key)
        self.assertNotEqual(Replay.CACHED, Replay.ORIGINAL)

    def test_reject_swapped_or_oversized_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            file = Path(tmp)/"fixture.h"
            file.write_bytes(b"\n")
            with self.assertRaises(ValueError):
                Replay.read(file, Replay.CACHED)
            file.write_bytes(bytes(128*1024+1))
            with self.assertRaisesRegex(ValueError, "Oversized"):
                Replay.read(file, Replay.CACHED)

    def test_paired_summary(self):
        lines = "\n".join(f"pair {i} {10+i%2} {5+i%2}" for i in range(12))
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            Replay.summarize(lines)
        self.assertIn("47.62%", buf.getvalue())
        self.assertIn("12 of 12", buf.getvalue())
        with self.assertRaises(ValueError):
            Replay.summarize(lines+"\npair 11 2 1")
