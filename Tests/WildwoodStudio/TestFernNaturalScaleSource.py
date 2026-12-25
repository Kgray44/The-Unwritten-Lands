from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source"/"UnwrittenLands"/"WildwoodStudio"
class TestFernNativeScale(unittest.TestCase):
 def test_visual_only_boundary(self):
  art=(R/"ForestArt.h").read_text(encoding="utf8")
  stage=art.split("// Final visual-only pass",1)[1].split("std::sort(plan.Items.begin()",1)[0]
  self.assertIn("p.Kind!=Role::Fern",stage);self.assertIn("p.Interaction!=Contact::Rooted",stage);self.assertIn("&&!farOnly",stage)
  self.assertIn("p.Variant=C.Variant;p.Scale=C.Scale",stage)
  for token in ("p.Id=","p.Kind=","p.ParentId=","p.X=","p.Y=","p.Z=","p.HeelRadiusM=","p.Interaction="):
   self.assertNotIn(token,stage)
  self.assertIn("plan.FernNewMaxWidth",stage)
 def test_native_trial_private_only(self):
  native=(R/"ForestArtNative.cpp").read_text(encoding="utf8")
  gate=native.split("const bool FernTrial=",1)[1].split("Measured.FernNaturalScale",1)[0]
  for t in ("ReviewedV2Requested()","WITH_EDITOR && UE_BUILD_DEVELOPMENT","StudioSeatWitness","StudioCC0Production","WayfinderTest-Studio-Coverage-FernScale-","Measured.CanopyGroundResponse"):
   self.assertIn(t,gate)
  self.assertIn("StudioFernNaturalScale",(R/"StudioRoute.h").read_text(encoding="utf8"))
  self.assertIn("STUDIO_FERN_NATIVE_SCALE",(R/"StudioWorld.cpp").read_text(encoding="utf8"))
  self.assertIn("STUDIO_FERN_SCALE_BATCH",native);self.assertIn("Actual.GetScale3D()",native)
if __name__=="__main__":unittest.main()
