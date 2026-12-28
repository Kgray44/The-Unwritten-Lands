import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class Source(unittest.TestCase):
    def test_pure(self):
        x=(ROOT/'Source/UnwrittenLands/Tailor/EmbroideryEdit.h').read_text()
        self.assertIn('#include "SewnOutline.h"',x)
        for token in ('Adopt(','StitchBook','Pattern&','UObject','Actor','FieldAuthority','Consume','65531'):
            self.assertNotIn(token,x)
    def test_malformed_getters(self):
        x=(ROOT/'Source/UnwrittenLands/Tailor/EmbroideryEdit.h').read_text()
        for token in ('return Valid() ? 72+24*Grade : 0','return Valid() ? 108+36*Grade : 0','if (!Valid()) return false;','if (!Valid() || Pin<0 || Pin>=Pins) return {};'):
            self.assertIn(token,x)
    def test_contract(self):
        x=(ROOT/'Source/UnwrittenLands/Tailor/EmbroideryEdit.h').read_text()
        for token in ('if (Edge || !Face || I<1) return','Distance[At]<=Near*Near','Span.Includes(I)','Earlier.size()>=16','if (ShowingSource) return false'):
            self.assertIn(token,x)
if __name__=='__main__':unittest.main()
