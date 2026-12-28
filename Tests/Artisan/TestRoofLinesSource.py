from pathlib import Path
import unittest
class RoofLinesSource(unittest.TestCase):
    def test_guarded_rational_geometry(self):
        source=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Artisan/RoofLines.h").read_text()
        self.assertIn("if (!Valid()) return 0;",source)
        self.assertIn("return Valid() && Radius",source)
        self.assertIn("Width<30 || Width>2000",source)
        self.assertIn("Long<=2",source)
    def test_pure_closure(self):
        source=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Artisan/RoofLines.h").read_text()
        includes=[x for x in source.splitlines() if x.startswith("#include")]
        self.assertEqual(includes,["#include <cstdint>","#include <cmath>"])
        for forbidden in ('#include "', 'UWorld', 'UObject', '/Game/', 'D:/', 'C:/', 'AuthoredStock'):
            self.assertNotIn(forbidden,source)
if __name__=="__main__": unittest.main()
