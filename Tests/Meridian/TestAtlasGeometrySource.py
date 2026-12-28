from pathlib import Path
import unittest
class AtlasSource(unittest.TestCase):
    def test_geometry_scope(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Meridian/AtlasGeometry.h").read_text()
        self.assertIn("Pencil",s if "Pencil" in s else s.title())
        self.assertIn("no smoothing".lower(),s.lower())
        self.assertIn("if (!Continuous",s)
        self.assertIn("const auto Valid=[]",s)
    def test_pure_closure(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Meridian/AtlasGeometry.h").read_text()
        self.assertEqual([x for x in s.splitlines() if x.startswith("#include")],["#include <array>","#include <algorithm>","#include <cmath>","#include <limits>"])
        for x in ("UWorld","UObject","/Game/","C:/","D:/","AuthoredStock"):
            self.assertNotIn(x,s)
if __name__=="__main__":unittest.main()
