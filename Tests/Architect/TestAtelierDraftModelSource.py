from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
SRC=(ROOT/"Source/UnwrittenLands/Architect/AtelierDraftModel.h").read_text()

class SourceContract(unittest.TestCase):
    def test_nonphysical(self):
        for forbidden in ("CoreMinimal.h","SpawnActor","ConfirmPlacement","FHomeLedger","SaveGame","Issue("):
            self.assertNotIn(forbidden,SRC)
        self.assertIn("return Snap(Aim,false)",SRC)
        self.assertIn("S.Enabled && S.Accepted",SRC)
        self.assertIn("Frame-Painted<=1",SRC)
        self.assertIn("Scope.Painted<=LastPainted",SRC)
    def test_history_bounds(self):
        self.assertIn("Limit=24",SRC)
        self.assertIn("Ranges=6",SRC)
        self.assertIn("Undone=0",SRC)
        self.assertIn("if (!ResetArmed)",SRC)

if __name__=="__main__":
    unittest.main()
