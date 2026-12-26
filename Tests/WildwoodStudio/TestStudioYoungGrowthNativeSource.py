import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
N=(R/'StudioYoungGrowthNative.h').read_text(encoding='utf8')
W=(R/'StudioWorld.cpp').read_text(encoding='utf8')
F=(R/'ForestArtNative.cpp').read_text(encoding='utf8')
S=(R/'StudioRoute.h').read_text(encoding='utf8')
class NativeYoung(unittest.TestCase):
 def test_private_scope_and_no_fallback(self):
  for token in ('StudioYoungGrowthPrivate.h','No private Maple/Beech','StudioYoungGrowthReceipt.json','ContentSHA1','Mesh->IsNaniteAssembly()','MeshBoneData.Num()!=S.Bones','Wind.AdmitAsset'):
   self.assertIn(token,N)
  self.assertIn('YoungGrowthNative::AssetCount()',F)
  self.assertIn('YoungGrowthNative::Admit(Wind,Error)',F)
  self.assertIn('WayfinderTest-Studio-Coverage-YoungGrowth-',S)
  self.assertIn('YoungGrowthRequested()&&!YoungGrowthCommandScope()',S)
 def test_actual_source_support_and_registration(self):
  for token in ('Terrain.LineTraceComponent','S.SupportCount','GetInstanceTransform','GetTransformProvider()!=Provider','Provider->IsGpuOnly()','NativeNanite=Proxy->IsNaniteMesh()','Trunk->LineTraceComponent','Materials(Batch->GetMaterial(0),Batch->GetMaterial(1),*S)'):
   self.assertIn(token,N)
  self.assertIn('Canopy&&WildwoodStudio::YoungGrowthCommandScope()',W)
  self.assertIn('YoungGrowthPalette::Plan(Plan,Halo,Profiles',W)
  self.assertIn('YoungGrowthPalette::IsAnchor(P)&&P.Group==ForestArt::Assembly::Midstory',W)
  self.assertIn('RetireTile(Owner,*Tile);Failed.Add(Key);return false;',W)
if __name__=='__main__':unittest.main()
