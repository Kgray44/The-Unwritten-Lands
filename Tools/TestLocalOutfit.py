from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import LocalOutfit as outfit


class PrivateGarments(unittest.TestCase):
    def setUp(self):
        root = TemporaryDirectory()
        self.addCleanup(root.cleanup)
        self.source = Path(root.name).resolve() / "authored"
        self.stage = self.source.parent / "stage"
        bindings = {"boots": sha256(b"boots").hexdigest(), "coat": sha256(b"coat").hexdigest()}
        self.enterContext(patch.object(outfit, "BOUND", bindings))
        (self.source / outfit.TAILOR).mkdir(parents=True)
        for name in bindings:
            (self.source / outfit.TAILOR / name).write_bytes(name.encode())

    def test_only_expected_files_and_idempotent_reuse(self):
        (self.source / outfit.TAILOR / "extra").write_bytes(b"unrelated")
        first = outfit.install(self.source, self.stage)
        self.assertEqual(first, outfit.install(self.source, self.stage))
        self.assertEqual(sorted(p.name for p in (self.stage / outfit.TAILOR).iterdir()), ["boots", "coat"])
        self.assertEqual(len(first), 2)

    def test_missing_input_blocks_entire_set(self):
        (self.source / outfit.TAILOR / "coat").unlink()
        with self.assertRaises(ValueError):
            outfit.install(self.source, self.stage)
        self.assertFalse(self.stage.exists())

    def test_never_replace_modified_binding(self):
        outfit.install(self.source, self.stage)
        changed = self.stage / outfit.TAILOR / "boots"
        changed.write_bytes(b"human edit")
        with self.assertRaises(ValueError):
            outfit.install(self.source, self.stage)
        self.assertEqual(changed.read_bytes(), b"human edit")
