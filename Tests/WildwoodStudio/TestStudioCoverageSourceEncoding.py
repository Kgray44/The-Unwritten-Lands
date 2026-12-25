"""Prevent recursive Windows encoding corruption of the macro seat diagnostic."""
from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
class CoverageSourceEncoding(unittest.TestCase):
 def test_macro_seat_diagnostic_is_bounded_ascii(self):
  raw=(R/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_bytes()
  lines=[x for x in raw.splitlines() if b"no actual dry unblocked 1.5" in x]
  self.assertEqual(lines,[b'            if(!Found)return MacroFail(TEXT("no actual dry unblocked 1.5-2.5m macro seat"));'])
  self.assertLess(max(map(len,raw.splitlines())),4096)
if __name__=="__main__":unittest.main()
