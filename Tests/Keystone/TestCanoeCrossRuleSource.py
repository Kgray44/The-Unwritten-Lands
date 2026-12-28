import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class Source(unittest.TestCase):
    def test_pure(self):
        x=(ROOT/'Source/UnwrittenLands/Keystone/CanoeCrossRule.h').read_text()
        self.assertIn('#include "Measurements.h"',x)
        for token in ('FromSaw','FromCradle','StockCovers','ReadTimber','ItemRef','Supplier','Actor','Origin','Claim'):
            self.assertNotIn(token,x)
    def test_model_alignment(self):
        x=(ROOT/'Source/UnwrittenLands/Keystone/CanoeCrossRule.h').read_text()
        p=(ROOT/'Source/UnwrittenLands/Artisan/CanoeLines.h').read_text()
        for token in ('B.LengthMm<2600','B.WidthMm-205','L.Beam<490','L.Beam>850','B.DepthMm<255','L.Floor<35','L.Floor>100','L.Wall<30','L.Wall>85'):
            self.assertIn(token,p)
        for token in ('Paddle=200000,Allowance=5000','2600000+d.Head+d.Tail','!d.Head && !d.Tail','std::min<Microns>(850','400+2*wall'):
            self.assertIn(token,x)
if __name__=='__main__':unittest.main()
