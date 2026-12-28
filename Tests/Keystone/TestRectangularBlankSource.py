import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class TestRectangularBlankSource(unittest.TestCase):
    def test_numerical_only(self):
        x=(ROOT/'Source/UnwrittenLands/Keystone/RectangularBlank.h').read_text()
        self.assertIn('#include "Measurements.h"',x)
        for token in ('UObject','Provenance::','GamePath','Actor','Claim','Issue','Receipt','Asset','Identity'):
            self.assertNotIn(token,x)
    def test_closed_surface_contract(self):
        x=(ROOT/'Source/UnwrittenLands/Keystone/RectangularBlank.h').read_text()
        for token in ('remaining!=decltype(remaining){}','!links.at(q).contains(p)','visited.size()==links.size()','measuredMm3==','v.size()>4096','f.size()>24576'):
            self.assertIn(token,x)
if __name__=='__main__':unittest.main()
