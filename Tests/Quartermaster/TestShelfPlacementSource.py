from pathlib import Path
import unittest
class ShelfPlacementSource(unittest.TestCase):
    def test_geometry_only_and_old_guard(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Quartermaster/ShelfGauge.h").read_text()
        for v in ("PaperScale(W,H,Half,Deep)","std::clamp(std::round","std::abs(Centre)<=2000","Centre+Radius+1<=Low","Need>4000","Low+Radius>High-Radius","ValidState() && Pieces && Need","Pieces<=96"):
            self.assertIn(v,s)
        for v in ("SpawnActor","MoveMembers(","Commit(","/Game/","C:/","D:/","AuthoredStock"):
            self.assertNotIn(v,s)
    def test_existing_and_new_fixtures(self):
        s=(Path(__file__).resolve().parent/"ShelfGauge.cpp").read_text()
        for v in ("Tampered.First","Other.Add(500,526)","Original=-20","X=-500","Need<=2*Half","CentreClear(2001."):
            self.assertIn(v,s)
if __name__=="__main__":unittest.main()
