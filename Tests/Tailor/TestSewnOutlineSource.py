from pathlib import Path
import unittest
class SewingSource(unittest.TestCase):
    def test_pure_hoop_and_stale_outline(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Tailor/SewnOutline.h").read_text()
        self.assertIn("Patch::Columns!=7 || Patch::Rows!=9",s)
        self.assertIn("Fresh.Points!=Points",s)
        self.assertIn("if (!Rim.Clear(Last,P)) return false",s)
    def test_pure_closure(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Tailor/SewnOutline.h").read_text()
        self.assertEqual([x for x in s.splitlines() if x.startswith("#include")],["#include <array>","#include <algorithm>","#include <cmath>","#include <optional>"])
        for x in ("UWorld","UObject","/Game/","C:/","D:/","AuthoredStock"):
            self.assertNotIn(x,s)
if __name__=="__main__":unittest.main()
