import unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
def read(p):return (W/p).read_text(encoding="utf8")
class Landscape(unittest.TestCase):
 def test_disposable_full_group_and_explicit_triage(self):
  c=read("StudioHanamiPreview02Contract.h");n=read("StudioHanamiPreview02Native.cpp")
  self.assertIn("mask==GroundGuildCandidate&&fixture&&unattended&&exactManifest&&fullGroup&&valleyWitness&&asyncRoute",c)
  self.assertIn("valleyCandidate==(arm==LandscapeArm::Candidate)",c)
  self.assertIn('HasComposite||HasCold||HasCoat||HasContinuity||HasFar||(HasTriage&&!LandscapePhoto)',n)
  self.assertIn('HasLandscapeGeo&&(!HasLandscape||HasTriage||!bFixtureProfile',n)
  self.assertIn('LandscapePhoto&&(!bFixtureProfile||HasLandscapeGeo||!',n)
  self.assertIn('StudioHanamiPreview02AsyncRoute',n)
  self.assertIn('GroupMode==TEXT("ground-guild")&&!HasTriage',n)
  self.assertIn('same_camera_claim=0 attribution=0 owner=0 release=0',n)
  self.assertIn("r.Profile==Owner&&!r.Unattended&&r.Requested==Composed&&r.ActualReviewed",c)
 def test_one_source_each_role(self):
  h=read("StudioHanamiPreview02Native.h");s=read("StudioHanamiSpringFloorScope.h");w=read("StudioWorld.cpp")
  self.assertIn("HanamiPreview02LandscapeArm()!=HanamiPreview02::LandscapeArm::Off)return HanamiPreview02::WorldCompositeArm::Candidate",h)
  self.assertIn("HanamiPreview02LandscapeArm()!=HanamiPreview02::LandscapeArm::Off)return 3",s)
  self.assertIn("actual_samples=291",w)
  self.assertIn("source_sha1=%s source_vertices=%llu source_faces=%u",w)
  self.assertIn("STUDIO_MIXED_WALK_ASYNC_PLAN_COMPLETE",w)
if __name__=="__main__":unittest.main()
