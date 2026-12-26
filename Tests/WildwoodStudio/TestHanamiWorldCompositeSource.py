import unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
def read(p):return (W/p).read_text(encoding="utf8")
class Composite(unittest.TestCase):
 def test_exact_review_fixture_not_owner(self):
  s=read("StudioHanamiPreview02Native.cpp");c=read("StudioHanamiPreview02Contract.h")
  for v in ("-WorldComposite-","world_composite_fixture_mask","AdmitWorldComposite(CompositeArm,Requested,bFixtureProfile,FApp::IsUnattended(),SameDLL,true)","per_feature_readback_required=1"):
   self.assertIn(v,s)
  self.assertIn("r.Profile==Owner&&!r.Unattended&&r.Requested==Composed&&r.ActualReviewed",c)
  self.assertIn("fixture&&unattended&&exactManifest&&separateDiagnostics",c)
 def test_independent_arms(self):
  s=read("StudioHanamiPreview02Native.cpp")
  self.assertIn("(HasCoat&&HasPhotometric)",s)
  self.assertIn("(HasCold&&(HasCoat||HasPhotometric||HasTriage))",s)
  self.assertIn('(HasComposite&&(HasCoat||HasPhotometric||HasCold||Seen.Contains(TEXT("studiohanamipreview02geotriage"))))',s)
  self.assertIn("combined_visual_only=1 attribution=0 owner=0 release=0",s)
  self.assertIn("HasComposite&&Requested==GroundGuildCandidate&&GroupMode==TEXT(\"ground-guild\")",s)
  self.assertNotIn("HanamiPreview02-composite-review.manifest",s)
 def test_existing_owner_seams(self):
  c=read("StudioHanamiPreview02Contract.h")
  self.assertIn("WorldCompositeArm::Reference&&mask==Transformation",c)
  self.assertIn("WorldCompositeArm::Candidate&&mask==GroundGuildCandidate",c)
  self.assertIn("Composite==HanamiPreview02::WorldCompositeArm::Candidate?1:0",read("StudioHanamiSpringFloorScope.h"))
  self.assertIn("HanamiPreview02CompositeArm()==HanamiPreview02::WorldCompositeArm::Candidate?TEXT(\"oriented\")",read("StudioHanamiDenseLitterNative.h"))
if __name__=="__main__":unittest.main()
