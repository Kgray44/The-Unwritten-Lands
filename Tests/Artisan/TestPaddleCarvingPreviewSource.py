import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class TestPreview(unittest.TestCase):
    def test_portable(self):
        x=(ROOT/'Source/UnwrittenLands/Artisan/PaddleCarvingPreview.h').read_text()
        self.assertIn('#include "FirstPaddle.h"',x)
        for needle in ('UpdateClaims','PlanPaddle','FieldAuthority','Commit','Receipt','Actor','65531','UObject'):
            self.assertNotIn(needle,x)
    def test_snapshot_and_endpoints(self):
        x=(ROOT/'Source/UnwrittenLands/Artisan/PaddleCarvingPreview.h').read_text()
        for needle in ('Before!=*A || After!=*B','P.Sweep(0)!=0','P.Sweep(P.Span)!=P.VolumeMm3()','Time>=Seconds()','!std::isfinite(Time)','After.Removed<=Before.Removed'):
            self.assertIn(needle,x)
if __name__=='__main__':unittest.main()
