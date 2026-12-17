"""Check the review surface and composition with CPU scopes."""
import re
import unittest

from . import Compact
from ..Trace import MotionPatch


class CapacityTests(unittest.TestCase):
    original = (MotionPatch.ROOT / MotionPatch.SOURCE / Compact.FILE).read_text(encoding="utf-8")

    def test_insertion_only(self):
        result = Compact.generate(probe=True)
        self.assertEqual(result.replace(Compact.SELECT, "").replace(Compact.TRIAL, "")
                         .replace(Compact.PROMOTE, ""), self.original)
        self.assertNotIn("UL_MOTION_", result)
        self.assertLess(result.index("RainCompact"), result.index("RainSmallMesh"))
        self.assertLess(result.index("Written==(CompactQuads-1)*4"), result.index(Compact.GROW))
        self.assertLess(result.index(Compact.GROW), result.index("RainColors[Written++]"))
        for block in (Compact.TRIAL, Compact.SELECT, Compact.PROMOTE):
            self.assertTrue(block.startswith("#if UE_BUILD_DEVELOPMENT\n"))
            self.assertTrue(block.endswith("#endif\n"))
        with self.assertRaises(ValueError):
            Compact.compact(result)

    def test_scopes_and_diff(self):
        traced = Compact.generate(trace=True, probe=True)
        self.assertEqual(traced, Compact.compact(MotionPatch.instrument(Compact.FILE, self.original)))
        self.assertEqual(traced.count("UL_MOTION_COUNT(RainCreates,1)"), 1)
        self.assertEqual(traced.count("UL_MOTION_COUNT(RainUpdates,1)"), 1)
        for trace in (False, True):
            diff = Compact.generate(trace=trace)
            self.assertFalse(re.search(r"^-(?!-- )", diff, re.M))
            self.assertEqual(diff.count("+++ b/"), 2 if trace else 1)
            self.assertEqual(diff.count("RainCompact"), 1)

    def test_replay_contains_production_blocks(self):
        harness = Compact.generate(replay=True)
        self.assertEqual(harness.count(Compact.PROMOTE), 1)
        self.assertEqual(harness.count(Compact.GROW), 2)
        self.assertEqual(Compact.generate(replay=True, trace=True), harness)
        for a in ("RainVertices", "RainColors"):
            self.assertEqual(harness.count(a + ".SetNumUninitialized(2048*4)"), 1)
            self.assertEqual(harness.count(a + ".SetNumUninitialized(Next)"), 2)


if __name__ == "__main__":
    unittest.main()
