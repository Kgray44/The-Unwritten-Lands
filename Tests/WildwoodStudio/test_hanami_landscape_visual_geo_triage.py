from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
N=ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp"
U=ROOT/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp"
class LandscapeVisualGeo(unittest.TestCase):
 def test_closed_explicit_fixture_only(self):
  s=N.read_text()
  self.assertIn('HasLandscapeGeo&&(!HasLandscape||HasTriage||!bFixtureProfile||',s)
  self.assertIn('Seen.Contains(TEXT("studiohanamipreview02asyncroute"))',s)
  self.assertIn('TEXT("-LandscapeGeoTriage-")',s)
  self.assertIn('Requested==GroundGuildCandidate&&bFixtureProfile&&FApp::IsUnattended()&&SameDLL&&GroupMode==TEXT("ground-guild")',s)
  self.assertIn('DryValleyWitness&&!LandscapeAsync',s)
  self.assertIn('ContinuousDryValley==(Landscape==HanamiPreview02::LandscapeArm::Candidate)',s)
 def test_full_route_unchanged(self):
  s=N.read_text()
  self.assertIn('AdmitLandscape(Landscape,Requested,bFixtureProfile,FApp::IsUnattended(),SameDLL,GroupMode==TEXT("ground-guild")&&!HasTriage,DryValleyWitness,ContinuousDryValley,LandscapeAsync)',s)
  self.assertIn('async_route=1 full_group=1 same_camera_claim=0',s)
  self.assertIn('async_route=0 full_group=0 visual_geo_only=1',s)
 def test_only_explicit_geography_then_optics(self):
  s=N.read_text();u=U.read_text()
  self.assertIn('Preview02LandscapeGeoTriage()||Preview02GeoTriage()',s)
  self.assertIn('STUDIO_HANAMI_LANDSCAPE_GEO_TRIAGE skipped_long=1 new_long_claim=0 new_full_group_claim=0',s)
  self.assertIn('STUDIO_HANAMI_LANDSCAPE_GEO_TRIAGE_PASS mask=%u single_world=1 geography_forest_field=1 new_long_claim=0 new_full_group_claim=0',u)
  self.assertIn('STUDIO_HANAMI_PREVIEW02_GROUP_PASS mask=%u single_world=1 actual_independent_routes=1',u)
if __name__=="__main__":unittest.main()
