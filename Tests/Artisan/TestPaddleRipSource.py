import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class TestProjection(unittest.TestCase):
    def test_surface(self):
        source=(ROOT/'Source/UnwrittenLands/Artisan/PaddleRip.h').read_text()
        self.assertIn('#include "FirstPaddle.h"',source)
        self.assertIn('AssessPaddle(Local,Shape,true).Status!=FitStatus::Ready',source)
        self.assertIn('Billet Orient(Billet B',source)
        self.assertIn('if (Stop-Start>Best.Length())',source)
    def test_read_only(self):
        source=(ROOT/'Source/UnwrittenLands/Artisan/PaddleRip.h').read_text()
        for token in ('PlanPaddle','FieldAuthority','UpdateClaims','Encode','Decode','Consume','65531'):
            self.assertNotIn(token,source)
if __name__=='__main__':unittest.main()
