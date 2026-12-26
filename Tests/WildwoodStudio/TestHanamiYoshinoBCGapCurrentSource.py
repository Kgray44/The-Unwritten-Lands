from pathlib import Path
import unittest
W=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class BCGap(unittest.TestCase):
 def test_scope_and_exact_native_roster(self):
  r=(W/"StudioRoute.h").read_text();n=(W/"ForestArtNative.cpp").read_text()
  self.assertIn("!HanamiMappedV7Requested()||HanamiPreview02Requested()||HanamiAttendedPreviewRequested()",r)
  self.assertIn("if(HanamiBCScope()){\n#if STUDIO_YOSHINO_BC_PIN",n)
  self.assertIn("BCSources=2;",n)
  self.assertIn("TotalExpected=Expected+YoungSources+BrackenSources+BCSources",n)
  self.assertIn("Assets.Num()!=TotalExpected",n)
  self.assertIn("for(unsigned V:{YoshinoBC::B,YoshinoBC::C})",n)
  self.assertIn("!Wind.AdmitAsset(*Mesh,Error)",n)
 def test_actual_native_proof_not_plan_only(self):
  w=(W/"StudioWorld.cpp").read_text();n=(W/"ForestArtNative.cpp").read_text()
  for token in ("if(!Run.CGapActive||PhysicalRouteOnly)return MakeStudioArtPlanWithSample", "Exact->Variant!=WildwoodStudio::YoshinoBC::C","Matches!=1","Batch->GetInstanceTransform(Exact->SkinId","actual_exact_id_pose=1 actual_collider=1","STUDIO_HANAMI_CGAP_REGISTER_FAIL"):
   self.assertIn(token,w)
  for token in ("BC exact actual root and collider location","BC actual world/component source capsule mismatch","BC actual bark terrain support","MaxContact>2.5"):
   self.assertIn(token,n)
if __name__=="__main__":unittest.main()
