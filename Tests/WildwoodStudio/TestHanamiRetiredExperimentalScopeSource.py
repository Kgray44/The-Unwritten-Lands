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
if __name__=='__main__':unittest.main()
