from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
def read(path):return (ROOT/path).read_text(encoding='utf-8')
class HanamiNative(unittest.TestCase):
 def test_private_route_no_ordinary_preview(self):
  route=read('WildwoodStudio/StudioRoute.h')
  self.assertIn('HanamiStudio01',route);self.assertIn('StudioLocalPreviewV1',route)
  self.assertIn('WayfinderTest-Studio-Coverage-Biome-HanamiNative-',route)
  self.assertIn('HanamiYoshinoRequested())return false',route)
  self.assertIn('World->URL.HasOption(HanamiOption)&&!World->URL.HasOption(Option)',route)
  self.assertIn('Enter Hanami',read('UI/WayfinderMenu.cpp'))
 def test_authentic_original_native_gate(self):
  n=read('WildwoodStudio/ForestArtNative.cpp')
  y=n.split('static bool AdmitYoshino(')[1].split('bool MeasureNativeCrowns')[0]
  for tok in ('ApprovedWoodProfile','ContentSHA1','!=38','1958','SimulationGroups.Num()!=3','Trunks!=1','-679.656403','844.095276','MI_Yoshino_Cherry_01_Bark','MI_Yoshino_Cherry_01_Foliage','Wind.AdmitAsset','No private actual Yoshino geometry/wood approval header'):self.assertIn(tok,y)
  self.assertIn('STUDIO_HANAMI_YOSHINO_INSTANCE',n)
 def test_population_signature_not_generic_hardwood(self):
  b=read('WildwoodStudio/StudioBiomePopulation.h');f=read('WildwoodStudio/ForestArt.h')
  self.assertIn('L.LineageId==AdmittedSignature',b);self.assertIn('SignatureLineage!=BiomeRecipe::SignatureLineage::YoshinoCherry',b);self.assertIn('double(C.Hardwood)',b)
  self.assertIn('metrics&&metrics->Yoshino?s.Biome.YoshinoShare:0.',f)
  for tok in ('Role::Yoshino?1.:factor','p.YoshinoProxyRadiusM','std::hypot(p.X-other.X,p.Y-other.Y)<7.5','Role::Yoshino)continue;'):self.assertIn(tok,f)
 def test_real_walk_and_no_fake_geography(self):
  w=read('WildwoodStudio/StudioWorld.cpp');r=read('UI/WayfinderStudioCoverageReview.cpp')
  for tok in ('STUDIO_HANAMI_NATIVE_PLAN','lake_qualified=0','island_qualified=0','petals_qualified=0','NearSegment','STUDIO_HANAMI_RESIDENT'):self.assertIn(tok,w)
  for tok in ('World()->GetDeltaSeconds','DryCorridor','GameKey(EKeys::W,true)','STUDIO_HANAMI_NATIVE_WALK_PASS','post_commit_relocations=0','Station!=5','Motion->TravelM()'):self.assertIn(tok,r)
if __name__=='__main__':unittest.main()
