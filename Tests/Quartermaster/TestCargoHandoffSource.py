from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
SRC=(ROOT/"Source/UnwrittenLands/Quartermaster/CargoHandoff.h").read_text()
HISTORY=(ROOT/"Source/UnwrittenLands/Quartermaster/IndividualHistory.h").read_text()

class SourceContract(unittest.TestCase):
    def test_fresh_owner_boundary(self):
        self.assertIn("cannot authorize a future move",SRC)
        self.assertIn("Land->Graph==Actual",SRC)
        self.assertIn("P.Lift.World!=A.World",SRC)
        self.assertIn("return Root;",SRC)
        self.assertNotIn("AuthoredStock",HISTORY)
        self.assertNotIn("CoreMinimal.h",SRC)
    def test_replay_not_custody(self):
        self.assertIn("AdvanceCargo(J,Before",SRC)
        self.assertIn("P.Members[I]!=ItemRef",SRC)
        self.assertIn("R.Confirmed",SRC)

if __name__=="__main__":
    unittest.main()
