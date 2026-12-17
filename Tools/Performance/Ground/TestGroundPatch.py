"""Verify the review boundary and both old and planned paths without touching the game."""
import unittest
from . import GroundPatch as patch
from . import GroundReplay as replay


class PatchTests(unittest.TestCase):
    text = (patch.ROOT / patch.MODULE / "Creek.cpp").read_text(encoding="utf-8")

    def test_source_drift(self):
        with self.assertRaises(ValueError):
            patch.creek(self.text + "// review\n")
        with self.assertRaises(ValueError):
            patch.creek(patch.creek(self.text))
        with self.assertRaises(ValueError):
            patch.replace("repeat repeat", "repeat", "")
        with self.assertRaises(ValueError):
            patch.between("yx", "x", "y")

    def test_review_scope(self):
        full = patch.generate(probe=True)
        self.assertEqual(patch.generate().count("+++ b/"), 1)
        self.assertIn('#if UE_BUILD_DEVELOPMENT\n    if (FParse::Param(FCommandLine::Get(),TEXT("GroundLayout")))', full)
        for anchor, end in (("    auto Node=", "    for (int Y=-128;"),
                            ("        const int Mid=Bed.Add", "        auto Edge=")):
            self.assertEqual(patch.between(self.text, anchor, end), patch.between(full, anchor, end))
        after = "    for (int I=Offset;I<Offset+P.Num();++I)"
        last = "(FPlatformTime::Seconds()-Start)*1000.);"
        self.assertEqual(patch.between(self.text, after, last), patch.between(full, after, last))
        self.assertIn("GENESIS_GROUND_LAYOUT active=", full.split(last)[1])
        self.assertEqual(self.text.split("FCoastalWater AIsland::CreekAt")[1],
                         full.split("FCoastalWater AIsland::CreekAt")[1])
        for call in ("Layout.Defer(", "Stitched.Reserve(", "Layout.Finish(D)", "Coast::RillPatch(",
                     "Index.FindChecked(", "BedIndices=MoveTemp(Stitched);"):
            self.assertEqual(full.count(call), 1)
        self.assertLess(full.index("for (const auto& Work : Seams)"), full.index(after))

    def test_replay_extraction(self):
        try:
            full = replay.generate()
        except ValueError as error:
            if "Need the local comparison fixtures" in str(error):
                self.skipTest(str(error))
            raise
        self.assertEqual(full.count("Coast::RillPatch("), 2)
        self.assertEqual(full.count("Layout.Defer("), 1)
        self.assertEqual(full.count("Index.FindChecked("), 2)
        self.assertIn("Options.Custom) Layout.Include(127,0)", full)
        self.assertNotIn("NewObject<", full)
        self.assertNotIn("PackFlow(", full)
        self.assertNotIn("Options.Custom", patch.generate(probe=True))


if __name__ == "__main__":
    unittest.main()
