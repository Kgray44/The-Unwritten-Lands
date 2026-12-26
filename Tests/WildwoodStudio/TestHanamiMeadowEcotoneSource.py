import unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Ecotone(unittest.TestCase):
 def test_actual_owner_separate_scope(self):
  r=(W/'StudioRoute.h').read_text(encoding="utf-8"); self.assertIn('HanamiMeadowEcotoneScope()',r); self.assertIn('HanamiMeadowIrregularScope()',r);self.assertIn('!HanamiAttendedPreviewRequested()',r);self.assertIn('-EcotoneMeadow-',r)
  self.assertIn('HanamiMeadowEcotoneScope()', (W/'StudioWorld.cpp').read_text(encoding="utf-8"))
 def test_continuous_habitat_existing_physics(self):
  f=(W/'ForestArt.h').read_text(encoding="utf-8").split('void AppendHanamiMeadowV9',1)[1].split('// Named biome admission',1)[0]
  for p in ('Ecotone::OpenOpportunity','Ecotone::ParentReachM','Ecotone::CellRank','Noise::Candidate','Noise::Separated','PhysicalConflict(P,Old)','P.ParentId=P0->Id','M::RootCap','M::PatchCap','C::Fits'):self.assertIn(p,f)
  self.assertIn('for(double DY=.25;DY<2.;DY+=.5)',f)
  self.assertIn('Plan.HanamiV9AdditiveRoots',f)
  self.assertIn('AppendHanamiMeadowV9Phase(Plan,Seed,sample,clear,Metrics,Crowns,Midstory,false)',f)
  self.assertIn('actual_habitat_mask=1 optical_cover=0 release=0',(W/'StudioWorld.cpp').read_text(encoding="utf-8"))
if __name__=='__main__':unittest.main()
