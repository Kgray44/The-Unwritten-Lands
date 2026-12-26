from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class RetiredScope(unittest.TestCase):
 def test_retired_is_disposable_only(self):
  s=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  self.assertIn('const bool RetiredExperimental=DisposableFailFast&&FPaths::IsSamePath(Project,Root/TEXT("WildwoodStudioV2Runtime/b904c3acad5e/Project"));',s)
  self.assertIn('&&!RetiredExperimental)))return Reject(TEXT("project_directory"));',s)
  self.assertIn('bFixtureProfile&&!bOwnerProfile&&FApp::IsUnattended()',s)
 def test_follow_is_typed_disposable_only(self):
  s=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  self.assertIn('TEXT("StudioHanamiPreview02SharedSwardFollow")',s.split('const TArray<FString> FixtureOnly=')[1].split(';')[0])
  self.assertIn('if(SharedSwardFollow&&(!DisposableFailFast||!RichMapComposite||!SharedSward||',s)
  self.assertIn('Contains(TEXT("-SwardFollow-"),ESearchCase::CaseSensitive)))return Reject(TEXT("shared_sward_follow_fixture_only"));',s)
 def test_follow_compact_profile_only(self):
  s=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  self.assertIn('Contains(TEXT("-LandscapeGeoTriage-"),ESearchCase::CaseSensitive)&&!SharedSwardFollow)))return Reject',s)
  self.assertIn('if(HasLandscapeGeo&&(!HasLandscape||HasTriage||!bFixtureProfile||',s)
  profile=Path(r'D:\UnwrittenLands\Tests\WayfinderTest-Studio-Review-Preview02-ffff-Grouped-Landscape-GroundGuild-DryValley-RichVisual-ContinuousDryValley-MappedWoodland-RichMapComposite-EyePair-SwardFollow-r')
  self.assertLess(len(str(profile/'Saved/Screenshots/Preview02Forest/HanamiWalk04View7Auto.png')),260)
 def test_bc_native_qualified_namespace(self):
  s=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
  self.assertIn('if(WildwoodStudio::YoshinoBC::Variant(P.Variant))',s)
  self.assertIn('SourceProfile=P.Variant==WildwoodStudio::YoshinoBC::B?',s)
  self.assertNotIn('if(YoshinoBC::Variant(P.Variant))',s)
if __name__=='__main__':unittest.main()
