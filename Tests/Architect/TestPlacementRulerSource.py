from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
RULER=(ROOT/"Source/UnwrittenLands/Architect/PlacementRuler.h").read_text()
MEASURE=(ROOT/"Source/UnwrittenLands/Keystone/Measurements.h").read_text()

class RulerSource(unittest.TestCase):
    def test_local_exact_model(self):
        self.assertIn("2'000'000", RULER)
        self.assertIn("Keystone::Inch/8", RULER)
        self.assertIn("Representable()", RULER)
        self.assertIn("25'400",MEASURE)
        for forbidden in ("CoreMinimal.h","SaveGame","UWorld","/Game/"):
            self.assertNotIn(forbidden,RULER+MEASURE)
    def test_no_precommit(self):
        self.assertIn("Entry.Open",RULER)
        self.assertIn("Next< -Limit || Next>Limit",RULER)
        self.assertIn("Microns Original;",MEASURE)

if __name__=="__main__":
    unittest.main()
