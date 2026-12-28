from pathlib import Path
import unittest
class HearthFurnitureSource(unittest.TestCase):
    def test_boundaries(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Hearth/BackrestFit.h").read_text()
        for v in ("Space/Radius","Angle>=7.","Degrees-std::max","PriorBegin+(Returning","ChairSolids","if (Style!=1 && Style!=2)","if (Style<0 || Style>2) return;"):
            self.assertIn(v,s)
        for v in ("SetActor","ApplyPose","SpawnActor","/Game/","D:/","C:/"):
            self.assertNotIn(v,s)
    def test_pure(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Hearth/BackrestFit.h").read_text()
        self.assertEqual([x for x in s.splitlines() if x.startswith("#include")],["#include <algorithm>","#include <cmath>","#include <initializer_list>"])
if __name__=="__main__":unittest.main()
