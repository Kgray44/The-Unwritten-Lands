import unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Test(unittest.TestCase):
 def test_source_and_world_distinct(self):
  s=(W/'HanamiCompactFSourceFit.h').read_text(encoding='utf-8')
  for x in ('ActualSourceReviewed','SourceCapsuleMarginM<.01','LowerSkirt','P.SeatRadiusM','P.CrownClearanceM','if(!Root','if(!Traversal','Q.HeightM>R.GroundM+.04','Gap>.01','-Gap>.20','H.Biome.YoshinoShare>=.25'):
   self.assertIn(x,s)
  self.assertFalse((W/'HanamiCompactFSourceGeometryPrivate.h').exists())
if __name__=='__main__':unittest.main()
