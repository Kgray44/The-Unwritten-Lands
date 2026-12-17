from pathlib import Path
import tempfile
import unittest
from . import Trial as t


class RowGrid(unittest.TestCase):
    def test_reject_oversize_and_drift(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/"source.h"
            for data in (b"x", b"x"*131073):
                path.write_bytes(data)
                with self.assertRaises(ValueError):
                    t.checked(path, t.PINS["ShoreGrid.h"])
        with self.assertRaises(ValueError):
            t.once("xx", "x", "y")

    def test_editor_standalone_path_and_full_fallback(self):
        src, test = t.inputs(t.ROOT)
        change = t.island(src["Island.cpp"])
        self.assertIn("#if WITH_EDITOR\n        const bool Rows=GetNetMode()==NM_Standalone", change)
        self.assertIn('TEXT("ShoreRows")', change)
        self.assertIn("constexpr bool Rows=false", change)
        self.assertLess(change.index("Coast::ShoreRowOrder"), change.index("Cache.Init(-1,Rows"))
        self.assertIn("else Coast::ShoreGrid<Width>", change)
        self.assertEqual(change.count("Grid.Refine(A,B,C,Mid,Emit)"), 1)
        self.assertEqual(change.count("OutletEdges.Add(Key,Id)"), 1)
        self.assertIn("assert(after<before)", t.fixture(test))
        self.assertIn("assert(boundary==1024)", t.fixture(test))
        wet = t.fixture(test, runoff=True)
        self.assertIn("dry.WithRunoff(wet)", wet)
        self.assertIn("assert(after<before);\n        }", wet)
        if "CoastRunoff.h" in src:
            marker = "void AIsland::ApplyWeather("
            original = src["Island.cpp"]
            self.assertEqual(change[change.index(marker):], original[original.index(marker):])
            self.assertIn("Outflow.WithRunoff(LastWetness)", change)
            if "GENESIS_FOAM_JOIN" in original:
                # Both refinement paths feed the same completed water lattice.
                finish = "Triangles=MoveTemp(Detailed);"
                self.assertEqual(change[change.index(finish):], original[original.index(finish):])
                self.assertLess(change.index("else Coast::ShoreGrid<Width>"), change.index(finish))
                self.assertIn("SignedUV[I].Y=2.+Feed-", change)
                self.assertIn('TEXT("RiverMouth"),FLinearColor(Outflow.X,Outflow.Y,LastWetness)', change)

    def test_one_shared_predicate(self):
        src, _ = t.inputs(t.ROOT)
        change = t.header(src["ShoreGrid.h"])
        self.assertEqual(change.count("std::max(x,y)>-1.2"), 1)
        self.assertEqual(change.count("ShoreMidpoint<Width>"), 2)
        self.assertEqual(t.patch(t.ROOT).count("+++ b/"), 2)
        with self.assertRaises(ValueError):
            t.header(change)
