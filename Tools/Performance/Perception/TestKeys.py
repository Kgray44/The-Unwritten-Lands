"""Synthetic records. Key counts are never a transform, pixel or byte proof."""
import subprocess
import unittest

from . import KeyPatch, Receipt
from .TestReceipt import HOST, PEER, COMMAND, fixture

KEY = ("GENESIS_TILE_KEYS role=host n=4 start=3 end=3 peak=4 keys=13 bare=4 "
       "added=2 removed=2 burst=1 plants=12 returned=2 same=1 same_bare=0 matched_plants=5 "
       "resized=0 expired=1 evicted=0 total_us=4.000000 max_us=1.500000")


def sample():
    log, header, rows = fixture()
    line = "GENESIS_VIEW_AUDIT role=host"
    pair = "\n".join((KEY, HOST, KEY.replace("host", "peer"), PEER, line))
    return log.replace(line, pair), header, rows


class Keys(unittest.TestCase):
    def test_trial_patch(self):
        diff = KeyPatch.patch()
        self.assertEqual(diff.count("--- a/"), 6)
        self.assertNotIn("Meadow.cpp", diff)
        self.assertIn("const auto& AuditMeadowKeys() const", diff)
        self.assertIn("PerceptionKeys", diff)
        source = (KeyPatch.base.ViewTrial.ROOT/KeyPatch.ISLAND).read_text(encoding="utf8")
        result = KeyPatch.generate(KeyPatch.ISLAND, source)
        def generated_lines(text):
            return [i for i, line in enumerate(text.splitlines(), 1) if "GENERATED_BODY" in line]
        self.assertTrue(generated_lines(source))
        self.assertEqual(generated_lines(source), generated_lines(result))
        self.assertIn("AuditMeadowKeys", result.split("bool AddMissingGroveCollision();")[1].split("#endif")[0])
        for name in KeyPatch.PINS:
            with self.assertRaises(ValueError):
                KeyPatch.generate(name, "changed")
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"], input=diff.encode(),
                       cwd=KeyPatch.base.ViewTrial.ROOT, timeout=15, check=True)

    def test_exact_key_control(self):
        cmd = COMMAND+" -PerceptionKeys"
        Receipt.control(cmd, True, True)
        for bad in (COMMAND, cmd.replace("-PerceptionAudit", ""), cmd+" -PerceptionKeys"):
            with self.assertRaises(ValueError):
                Receipt.control(bad, True, True)
        for mode in ((True, False), (False, True)):
            with self.assertRaises(ValueError):
                Receipt.control(cmd, *mode)

    def test_two_worlds(self):
        out = Receipt.verify(*sample(), True, True)
        self.assertEqual(out["mode"], "keys")
        self.assertEqual(out["host"]["keys"]["same"], 1)
        self.assertEqual(out["peer"]["keys"]["same_populated"], 1)
        self.assertEqual(out["peer"]["keys"]["returned_fraction"], 1.)
        self.assertIsNone(out["host"]["keys"]["reusable_transforms"])
        self.assertIsNone(out["peer"]["keys"]["saved_bytes"])
        with self.assertRaises(ValueError):
            Receipt.verify(*sample(), True)
        with self.assertRaises(ValueError):
            Receipt.verify(*fixture(), False, True)

    def test_reject_wrong_keys(self):
        log, header, rows = sample()
        for before, after in ((KEY, ""), (KEY, KEY+"\n"+KEY), (KEY, KEY.replace("host", "peer")),
                              (KEY+"\n"+HOST, HOST+"\n"+KEY), ("start=3", "start=4"), ("bare=4", "bare=3"),
                              ("matched_plants=5", "matched_plants=13"), ("resized=0", "resized=12"),
                              ("same=1", "same=3"), ("burst=1", "burst=0"), ("expired=1", "expired=25"),
                              ("peak=4", "peak=3"), ("peak=4", "peak=6"), ("same=1", "same=2"),
                              ("same_bare=0", "same_bare=1"), ("matched_plants=5", "matched_plants=0"),
                              ("instances=87", "instances=12961"), ("empty=1", "empty=2"),
                              ("n=4 start", "n=3 start"), ("total_us=4", "total_us=8")):
            self.assertIn(before, log)
            with self.subTest(before=before), self.assertRaises(ValueError):
                Receipt.verify(log.replace(before, after, 1), header, rows, True, True)
