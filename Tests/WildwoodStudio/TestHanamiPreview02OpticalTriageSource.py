import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
N=(R/'WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
U=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text()
class OpticalTriageSource(unittest.TestCase):
 def test_exact_fixture_only(self):
  self.assertIn('TEXT("StudioHanamiPreview02OpticalTriage")};',N)
  self.assertIn('!(bFixtureProfile&&Has(FixtureOnly))',N)
  self.assertIn('Requested==Transformation&&GroupMode==TEXT("transformation")',N)
  self.assertIn('HasComposite&&Requested==GroundGuildCandidate&&GroupMode==TEXT("ground-guild")',N)
  self.assertIn('FParse::Param(Args,TEXT("StudioHanamiPreview02GeoTriage"))||!FParse::Param(Args,TEXT("StudioHanamiPreview02EyePair"))',N)
  self.assertIn('!FParse::Param(Args,TEXT("StudioHanamiPreview02EyePair"))',N)
  self.assertIn('Contains(TEXT("-OpticalTriage-"),ESearchCase::CaseSensitive)',N)
 def test_no_new_geo_long_claim(self):
  self.assertIn('Preview02OpticalTriage()?HanamiPreview02::GroupPhase::Forest:Preview02GeoTriage()?HanamiPreview02::GroupPhase::Geography:HanamiPreview02::GroupPhase::Long',N)
  self.assertIn('STUDIO_HANAMI_PREVIEW02_GROUP_START phase=3 mask=',N)
  self.assertIn('historical_long_geo_only=1 skipped_long=1 skipped_geography=1 new_long_claim=0 new_geo_claim=0 release=0',N)
  self.assertIn('STUDIO_HANAMI_PREVIEW02_OPTICAL_TRIAGE_PASS mask=%u single_world=1 forest_field=1 new_long_claim=0 new_geo_claim=0 owner_activation=0 release=0',U)
if __name__=='__main__':unittest.main()
