from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[2]
ARCH=ROOT/"Source/UnwrittenLands/Architect"

class FormworkSource(unittest.TestCase):
    def test_no_unpublished_owner_dependency(self):
        self.assertNotIn('#include "Beam.h"', (ARCH/"Formwork.h").read_text())
        self.assertIn('#include "../Homestead/HomePhysics.h"', (ARCH/"Panel.h").read_text())
        for name in ("Formwork.h","Profiles.h","Panel.h"):
            text=(ARCH/name).read_text()
            for forbidden in ("CoreMinimal.h","UWorld","SaveGame","/Game/"):
                self.assertNotIn(forbidden,text)
    def test_fail_closed_draft_guards(self):
        self.assertIn("Previous.empty()!=Original.empty()", (ARCH/"Formwork.h").read_text())
        self.assertIn("P.Type<Profile::Tower || P.Type>Profile::Spiral", (ARCH/"Profiles.h").read_text())
        self.assertIn("Part.Active || Part.Fitted()", (ARCH/"Panel.h").read_text())

if __name__=="__main__":
    unittest.main()
