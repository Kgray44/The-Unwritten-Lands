from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class TestTallOpenStock(unittest.TestCase):
 def test_preserves_scope(self):
  h=(R/"HanamiWildGrassPlan.h").read_text();n=(R/"StudioWildGrassNative.cpp").read_text();a=(R/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn("bool TallOpenStock=false",h)
  self.assertIn("if(TallOpenStock&&(!LowSward||!HighArea||FarOnly))",h)
  self.assertIn("PreferredTall&&!S.Low&&TallOpenWeight(Q,QL,QP)<=0.",h)
  self.assertIn("MaxUnits=1280,MaxRoots=32000,MaxFallback=1200000,MaxSource=12000000",h)
  self.assertIn("HighNearSelection{240,8400,200000,2400000}",h)
  self.assertIn("MinBurial=.003,MaxBurial=.033,MinEmergence=.006",h)
  self.assertIn("RootClear(X,Y,.004)",h)
  self.assertIn("S.TallOpenStock&&LowSward",n)
  self.assertIn("same_approved_material=1 native_scale=1 root_budget_unchanged=1 optical=0",n)
  self.assertIn("Outer-HAT-r01",a)
  self.assertIn('Seen.Contains(TEXT("studiohanamiwildgrasstallopenstock"))!=TallOpenNamed',a)
if __name__=="__main__":unittest.main()
