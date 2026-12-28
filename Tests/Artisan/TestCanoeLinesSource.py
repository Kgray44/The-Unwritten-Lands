from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[2]
SOURCE=(ROOT/"Source/UnwrittenLands/Artisan/CanoeLines.h").read_text()

class CanoeLinesSource(unittest.TestCase):
    def test_draft_only_owner_boundary(self):
        self.assertIn('#include "Dugout.h"', SOURCE)
        for forbidden in ("struct Issue", "struct Offer", "Publish(", "CanoeCargo.h", "BankGather.h", "CoreMinimal.h"):
            self.assertNotIn(forbidden, SOURCE)
    def test_refusals_and_conservation_owner(self):
        self.assertIn("if (!B.InteriorKnown)",SOURCE)
        self.assertIn("if (!Joined(D))",SOURCE)
        self.assertIn("AssessDugout(B,D,true)",SOURCE)
        self.assertIn("Unknown layout result",SOURCE)

if __name__=="__main__":
    unittest.main()
