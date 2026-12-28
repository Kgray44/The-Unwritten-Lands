"""Source-only contracts for the portable geometry layer; not native contact."""
import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class CampGeometry(unittest.TestCase):
    def test_readback_only_commits_after_valid_graph(self):
        src=(R/"Homestead/HomePhysics.h").read_text(encoding="utf8")
        fn=src.split("constexpr bool HoldsLoad",1)[1].split("constexpr bool ValidLength",1)[0]
        self.assertIn("Depth>=Count",fn)
        self.assertIn("Used[Parent]+=Plan[I].Demand",fn)
        self.assertEqual(fn.count("*Measured=Used"),1)
        self.assertGreater(fn.index("*Measured=Used"),fn.rindex("return false"))
    def test_geometry_does_not_own_world_or_stock(self):
        for name in ("Architect/CampSpace.h","Architect/BearingProbe.h","Architect/AimGuide.h","Homestead/HomeSpan.h"):
            text=(R/name).read_text(encoding="utf8")
            for token in ("SpawnActor","SetActor","NewObject","AddInventory","GrantStock","SetMovementMode","CoreMinimal.h"):
                self.assertNotIn(token,text)
        camp=(R/"Architect/CampSpace.h").read_text(encoding="utf8")
        self.assertIn("NoSide=-1",camp)
        self.assertIn("StepLimit=.5",camp)
if __name__=="__main__": unittest.main()
