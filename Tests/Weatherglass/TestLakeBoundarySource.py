from pathlib import Path
import unittest
class BoundarySource(unittest.TestCase):
    def test_readback_guards(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Atmosphere/LakeBoundary.h").read_text()
        self.assertIn("ValidColumn(source)",s)
        self.assertIn("observed||length==0.",s)
        self.assertIn("MeshWaterSourceBasin==basin",s)
        self.assertIn("!p.Channel",s)
    def test_pure_closure(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Atmosphere/LakeBoundary.h").read_text()
        self.assertEqual([x for x in s.splitlines() if x.startswith("#include")],["#include <algorithm>","#include <cmath>","#include <cstdint>"])
        for x in ("UWorld","UObject","/Game/","C:/","D:/","Rosewater","SeedNode"):
            self.assertNotIn(x,s)
if __name__=="__main__": unittest.main()
