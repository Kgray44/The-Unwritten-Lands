from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class TestHanamiWoodlandMap(unittest.TestCase):
 def test_scope(self):
  x=(S/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf8');h=(S/'StudioHanamiPreview02Native.h').read_text(encoding='utf8');self.assertIn('woodland_map_disposable_fixture_only',x);self.assertIn('!HasRichVisual||!HasMappedWoodland||!HasLandscapeGeo',x);self.assertIn('StudioHanamiPreview02WoodlandMap=',h);self.assertIn('V==TEXT("reference")?1:V==TEXT("candidate")?2:0',h)
 def test_short_disposable_scope_remains_closed(self):
  n=(S/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf8');w=(S/'StudioWorld.cpp').read_text(encoding='utf8');u=(S.parents[0]/'UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf8');self.assertIn('studiohanamipreview02woodlandmap',n[n.index('const bool ShortRichCoverage='):n.index('// Independent feature arms')]);self.assertIn('HanamiPreview02WoodlandMapArm()!=0&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-WoodlandMap-"),ESearchCase::CaseSensitive)',w);self.assertIn('HanamiPreview02WoodlandMapArm()!=0&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-WoodlandMap-"),ESearchCase::CaseSensitive)',u)
 def test_identity_and_protection(self):
  x=(S/'StudioBiomePopulation.h').read_text(encoding='utf8');h=(S/'HanamiWoodlandMap.h').read_text(encoding='utf8');self.assertIn('ExplicitWoodlandExpansion=false',x);self.assertIn('!Terrain.ContinuousDryValley',x);self.assertIn('WoodlandExpansion?HanamiWoodlandMap::PopulationSeedSalt:0u',x);self.assertIn('BaseKey',x);self.assertIn('D.RegionId==0x48410114u',x);self.assertIn('Raw.Wet||Raw.Channel',h);self.assertIn('Old.Biome.SignatureDistrictInterior>.42',h);self.assertIn('TargetHardwood=std::max(Hardwood,B.YoshinoShare)',h)
 def test_population_role_and_actual(self):
  x=(S/'ForestArt.h').read_text(encoding='utf8');w=(S/'StudioWorld.cpp').read_text(encoding='utf8');self.assertIn('metrics->HanamiWoodlandExpansion&&metrics->Valid()',x);self.assertIn('std::hypot(DX,DY)<.45*(Width+Neighbor)',x);self.assertIn('s.Biome.WoodlandMapStrength>.45?2u',x);self.assertIn('STUDIO_WOODLAND_MAP_TILE',w);self.assertIn('A.PhysicalCollider->IsRegistered()',w);self.assertIn('Registered!=Planned',w)
if __name__=='__main__':unittest.main()
