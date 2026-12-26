import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
N=(R/'WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
U=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text()
class GeoTriageSource(unittest.TestCase):
 def test_exact_fixture_only_and_no_new_mask(self):
  self.assertIn('TEXT("StudioHanamiPreview02GeoTriage"),TEXT("StudioHanamiPreview02OpticalTriage")};',N)
  self.assertIn('!(bFixtureProfile&&Has(FixtureOnly))',N)
  self.assertIn('!bFixtureProfile||Requested!=Transformation||GroupMode!=TEXT("transformation")',N)
  self.assertIn('Contains(TEXT("-GeoTriage-"),ESearchCase::CaseSensitive)',N)
  self.assertIn('Preview02GeoTriage()?HanamiPreview02::GroupPhase::Geography:HanamiPreview02::GroupPhase::Long',N)
 def test_starts_at_geo_only_for_explicit_triage_and_reports_no_long_claim(self):
  self.assertIn('STUDIO_HANAMI_PREVIEW02_GROUP_START phase=2 mask=',N)
  self.assertIn('STUDIO_HANAMI_PREVIEW02_GROUP_START phase=1 mask=',N)
  self.assertIn('historical_long_only=1 skipped_long=1 new_long_claim=0 release=0',N)
  self.assertIn('if(PreviewGroupPhase!=WildwoodStudio::HanamiPreview02::GroupPhase::None&&!WildwoodStudio::HanamiPreview02StartGrouped',U)
  self.assertIn('PreviewGroupPhase!=WildwoodStudio::HanamiPreview02::GroupPhase::Geography)',U)
  self.assertIn('STUDIO_HANAMI_PREVIEW02_GEO_TRIAGE_PASS mask=%u single_world=1 geography_forest_field=1 new_long_claim=0 owner_activation=0 release=0',U)
  self.assertIn('STUDIO_HANAMI_PREVIEW02_GROUP_PASS mask=%u single_world=1 actual_independent_routes=1 owner_activation=0 release=0',U)
if __name__=='__main__':unittest.main()
