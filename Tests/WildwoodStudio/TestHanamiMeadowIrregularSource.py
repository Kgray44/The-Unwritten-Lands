import unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Test(unittest.TestCase):
 def test_distinct_scope(self):
  r=(W/'StudioRoute.h').read_text(encoding='utf-8')
  for x in ('HanamiMeadowIrregularScope','StudioHanamiMeadowIrregular=','-IrregularMeadow-','HanamiMeadowV9Scope()'):self.assertIn(x,r)
 def test_budget_and_physical_owner(self):
  h=(W/'HanamiMeadowIrregular.h').read_text(encoding='utf-8')
  self.assertIn('CandidateCap=162',h);self.assertIn('MinCenterM=.18',h)
  f=(W/'ForestArt.h').read_text(encoding='utf-8').split('void AppendHanamiMeadowV9',1)[1].split('// Named biome admission',1)[0]
  for x in ('Irregular?Noise::CandidateCap:81u','Noise::Candidate','Noise::Separated','RootRadiusM','PhysicalConflict(P,Old)','PhysicalConflict(C.Item,Prior.Item)','A<8&&Fits','P.ParentId=P0->Id','M::RootCap','M::PatchCap','C::Fits'):self.assertIn(x,f)
  self.assertIn('optical_cover=0 release=0',(W/'StudioWorld.cpp').read_text(encoding='utf-8'))
if __name__=='__main__':unittest.main()
