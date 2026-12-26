"""Source contract only; exact physical/visual results require root-owned tests."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"Source/UnwrittenLands/WildwoodStudio"
class Scenic(unittest.TestCase):
    def test_protected_scenic_roles(self):
        s=(SRC/"HanamiScenicCherryForms.h").read_text()
        for a in ("Relationship::MixedApproach","Relationship::Island","Relationship::Meadow",
                  "YoshinoBC::LineageHabitat","age<.20||age>.72","SecondaryB"):
            self.assertIn(a,s)
    def test_after_canonical_admission(self):
        s=(SRC/"ForestArt.h").read_text()
        a=s.index("Scenic form selection occurs only AFTER canonical root reservation")
        self.assertGreater(a,s.index("if(layered){\n        const auto all=crowns;"))
        self.assertGreater(a,s.index("Explicit named landmark reservation"))
        self.assertLess(a,s.index("for(const auto& c:crowns)if(Owns(c,tx,ty)"))
        self.assertIn("bool HanamiScenicForms=false",s)
        self.assertIn("!metrics->HanamiScenicForms&&role==Role::AspenYoung",s)
        self.assertIn("P.Id==LandmarkId",s)
        self.assertIn("BCSeat(P,H,YoshinoBC::B,Q)",s)
    def test_actual_terrain_fixture(self):
        s=(ROOT/"Tests/WildwoodStudio/HanamiScenicCherryForms.cpp").read_text()
        for a in ("T.NaturalInletBanks=true","&Meso,&MesoStats,&Hummocks,&Historical,true,&Composition",
                  "P.X==Prior.X&&P.Y==Prior.Y&&P.Yaw==Prior.Yaw","Y::Exact(P.Variant",
                  "BC>0&&OriginalA>BC&&LandmarkA==1","actual_white=0 native=0 optical=0"):
            self.assertIn(a,s)
if __name__=="__main__":unittest.main()
