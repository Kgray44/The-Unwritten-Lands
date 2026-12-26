import unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
def read(p):return (W/p).read_text(encoding="utf8")
class Composite(unittest.TestCase):
 def test_exact_review_fixture_not_owner(self):
  s=read("StudioHanamiPreview02Native.cpp");c=read("StudioHanamiPreview02Contract.h")
  for v in ("-WorldComposite-","world_composite_review_absent","ReviewRows[1]==Lines[2]&&ReviewRows[2]==Lines[3]&&ReviewRows[3]==Lines[4]&&ReviewRows[4]==Lines[5]","Preview02Digest(Sidecar,4096)!=ReviewHash","HasComposite!=HasCompositeReview"):
   self.assertIn(v,s)
  self.assertIn("r.Profile==Owner&&!r.Unattended&&r.Requested==Composed&&r.ActualReviewed",c)
  self.assertIn("fixture&&unattended&&exactReview&&separateDiagnostics",c)
 def test_independent_arms(self):
  s=read("StudioHanamiPreview02Native.cpp")
  self.assertIn("(HasCoat&&HasPhotometric)",s)
  self.assertIn("(HasCold&&(HasCoat||HasPhotometric||HasTriage))",s)
  self.assertIn("(HasComposite&&(HasCoat||HasPhotometric||HasCold||HasTriage))",s)
  self.assertIn("combined_visual_only=1 attribution=0 owner=0 release=0",s)
 def test_existing_owner_seams(self):
  c=read("StudioHanamiPreview02Contract.h")
  self.assertIn("WorldCompositeArm::Reference&&mask==Transformation",c)
  self.assertIn("WorldCompositeArm::Candidate&&mask==GroundGuildCandidate",c)
  self.assertIn("Composite==HanamiPreview02::WorldCompositeArm::Candidate?1:0",read("StudioHanamiSpringFloorScope.h"))
  self.assertIn("HanamiPreview02CompositeArm()==HanamiPreview02::WorldCompositeArm::Candidate?TEXT(\"oriented\")",read("StudioHanamiDenseLitterNative.h"))
if __name__=="__main__":unittest.main()
