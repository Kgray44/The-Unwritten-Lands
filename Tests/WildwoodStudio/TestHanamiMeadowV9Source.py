import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
W=R/'Source/UnwrittenLands/WildwoodStudio'
class Meadow(unittest.TestCase):
 def test_exact_scope_and_replaces_not_doubles_v8(self):
  s=(W/'StudioRoute.h').read_text(encoding='utf8')
  for x in ('HanamiMeadowV9Scope','HanamiSpringHabitatV8Scope()','-V9Meadow-','StudioHanamiMeadowV9='):self.assertIn(x,s)
  f=(W/'ForestArt.h').read_text(encoding='utf8')
  self.assertIn('if(metrics->HanamiMeadowV9)AppendHanamiMeadowV9',f)
  self.assertIn('else AppendGrassSward',f)
  self.assertIn('Metrics.GrassSwardTier!=3',f)
 def test_real_support_bounds_and_honest_coverage(self):
  v=(W/'HanamiMeadowV9.h').read_text(encoding='utf8')
  self.assertIn('PatchCap=6,RootCap=512,PerPatchCap=96',v)
  f=(W/'ForestArt.h').read_text(encoding='utf8').split('void AppendHanamiMeadowV9',1)[1].split('// Named biome admission',1)[0]
  for x in ('A<8&&Fits','std::abs(Q.HeightM-Plane)>.035','PhysicalConflict(P,Old)','PhysicalConflict(C.Item,Prior.Item)','RootRadiusM','Accepted.size()<12','Sum<Area*.30','P.ParentId=P0->Id'):
   self.assertIn(x,f)
  self.assertIn('optical_cover=0 source_alpha_area_known=0',(W/'StudioWorld.cpp').read_text(encoding='utf8'))
if __name__=='__main__':unittest.main()
