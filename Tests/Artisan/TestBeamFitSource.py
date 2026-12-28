from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
SRC=(ROOT/"Source/UnwrittenLands/Artisan/BeamFit.h").read_text()
HISTORY=(ROOT/"Source/UnwrittenLands/Quartermaster/IndividualHistory.h").read_text()

class BeamFitSource(unittest.TestCase):
    def test_measurement_not_custody(self):
        for forbidden in ("struct BeamIntent","struct BeamAuthority","PrepareBeam(","BenchOffer.h","PhysicalCraftHistory.h","CoreMinimal.h"):
            self.assertNotIn(forbidden,SRC)
        self.assertNotIn("AuthoredStock",HISTORY)
        self.assertIn("H.Kind==HistoryKind::Gathered",SRC)
    def test_exact_fit_and_partition(self):
        self.assertIn("PlanLinearCut(Y.Useful,Want,P.Kerf)",SRC)
        self.assertIn("Part.Begin-Y.Beam.End==Y.Kerf",SRC)
        self.assertIn("!SurveyMatches(Survey)",SRC)
        self.assertIn("B.DryGrams-Y.Product.Dry-Y.Spare.Dry",SRC)

if __name__=="__main__":
    unittest.main()
