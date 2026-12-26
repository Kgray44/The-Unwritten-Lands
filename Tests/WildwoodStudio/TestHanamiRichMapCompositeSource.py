from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class T(unittest.TestCase):
 def test_composition_is_exact_and_disposable(self):
  n=(S/'StudioHanamiPreview02Native.cpp').read_text()
  gate=n[n.index('if(RichMapComposite){FString MapArm'):n.index('rich_map_independent_feature_scope')]
  for token in ('!bFixtureProfile','!SameDLL','!HasMappedWoodland','!HasWoodlandMap','!TerrainRaw','!HasLandscapeGeo','LandscapePhoto','HasMappedWave','HasPhotometric','Requested!=GroundGuildCandidate','GroupMode!=TEXT("ground-guild")','!DryValleyWitness','!ContinuousDryValley','-RichMapComposite-','MapArm!=TEXT("candidate")','MaterialArm!=TEXT("candidate")','RichBrackenD','SharedSward'):
   self.assertIn(token,gate)
  self.assertIn('(TerrainRaw&&!RichMapComposite)',n)
  self.assertIn('(!RichMapComposite&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-AntiRepeat-")',n)
  self.assertIn('attribution=0 same_camera_claim=0 owner=0 release=0',n)
 def test_short_photometric_is_separate(self):
  n=(S/'StudioHanamiPreview02Native.cpp').read_text();w=(S/'StudioWorld.cpp').read_text();u=(S.parent/'UI/WayfinderStudioCoverageReview.cpp').read_text()
  self.assertIn('Seen.Contains(TEXT("studiohanamipreview02photometric"))&&Seen.Contains(TEXT("studiohanamipreview02opticaltriage"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-RichPhoto-")',n)
  for x in (w,u):
   self.assertIn('HanamiPreview02PhotometricArm()!=0&&FParse::Param(Args,TEXT("StudioHanamiPreview02OpticalTriage"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-RichPhoto-")',x)
  self.assertIn('landscape_photometric_scope',n)
 def test_optional_assets_keep_native_proofs(self):
  r=(S/'StudioRoute.h').read_text();b=(S/'StudioBrackenNearNative.h').read_text();g=(S/'StudioSharedSwardNative.cpp').read_text()
  self.assertIn('return HanamiPreview02RichMapComposite()&&!FParse::Param(Args,TEXT("StudioBrackenNearTrial"))',r)
  self.assertIn('Variants.Num()==1&&Variants.Contains(3u)',b)
  for token in ('BrackenNearPrivate::Approved','StudioBrackenNearReceipt.json','SourceRead(Mesh,S)','Wind.AdmitAsset(*Mesh,Error)','PoseAndSupport'):
   self.assertIn(token,b)
  for token in ('StudioSharedSwardAdmission.json','SharedSwardApproved::MaterialSHA1','BermudaMediumSwardApproved::SealCount!=10','G::ExactSource','G::VerifyRow'):
   self.assertIn(token,g)
 def test_replacement_preserves_stock_accounting(self):
  p=(S/'StudioBrackenNearPlan.h').read_text();w=(S/'StudioWorld.cpp').read_text()
  self.assertIn('p.Group==Assembly::FernBed&&!p.HabitatRecoveryTriangles&&!p.HabitatLushRoot&&!p.HorizonRoot',p)
  self.assertIn('Plan.Items.size()+BrackenRows.size()-Actual',w)
  self.assertIn('StockCount+FieldCount+RecoveryCount+HorizonCount!=Tile->Instances',w)
if __name__=='__main__':unittest.main()
