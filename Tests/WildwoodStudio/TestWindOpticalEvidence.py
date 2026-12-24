import unittest
from pathlib import Path
import WindOpticalEvidence as E
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/UI"
def metric(value,root=0):
 return {"status":"MEASURED","root_median_motion_px":root,**{m:{n:{"p90_px":value} for n in ("crown_left","crown_right")} for m in ("global_residuals","anchored_residuals")}}
class OpticalEvidence(unittest.TestCase):
 def test_recovery_and_differential(self):
  good={"Calm":[metric(.3)]*3,"Gust":[metric(3.)]*3,"Recovery":[metric(.5)]*3}
  self.assertEqual(E.verdict(good),"DIFFERENTIAL_CROWN_OPTICAL_CANDIDATE")
  self.assertEqual(E.verdict({**good,"Gust":[metric(.7)]*3}),"RIGID_OR_UNMEASURED_CROWN")
  self.assertEqual(E.verdict({**good,"Gust":[metric(3.,4.)]*3}),"ROOT_NOT_STABLE")
  self.assertEqual(E.verdict({**good,"Recovery":[metric(3.)]*3}),"RECOVERY_UNRESOLVED")
  self.assertEqual(E.verdict({**good,"Gust":[metric(3.)]}),"INSUFFICIENT_TEXTURE")
 def test_scope_actual_sources_and_retirement(self):
  native=(ROOT/"WayfinderStudioWindOptical.cpp").read_text(encoding="utf8")
  route=(ROOT/"WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
  for t in ("StudioWindOptical","WayfinderTest-Studio-Coverage-","WildwoodStudio::Visiting"):
   self.assertIn(t,route)
  for t in (*E.NAMES,"Provider->IsGpuOnly()","GetInstanceTransform","P.Equals(S.Pose,.005)","SetViewTarget(C)","FScreenshotRequest::RequestScreenshot","ApplyLocalWindEdit","Wind(FVector2D::ZeroVector)","FVector2D(12,4)","DynamicWindAmplitude","S.Group->IsRegistered()","Rebind(*Site,S)","Recheck(*Site,*Walker,S)","matched_previous_pose=1","actual_old_unregistered=1","normal_shadows=1","Drift>.25||Angle>.05","full=%d","FrameCount=4"):
   self.assertIn(t,native)
  for t in ("SetDynamicShadows(false)","SetWorldScale3D(","SetTransformProvider(","SaveConfig(","NewObject<UInstancedSkinnedMeshComponent>"):
   self.assertNotIn(t,native)
  self.assertIn("STUDIO_ART_RETIRE tile=",(Path(__file__).with_name("WindOpticalEvidence.py")).read_text(encoding="utf8"))
  self.assertIn("StudioNativeArtLayer(Group,S.OwnedTile,S.FarLayer)",native)
  self.assertIn("ActualTile!=S.OwnedTile||ActualFar!=S.FarLayer",native)
  self.assertIn("CaptureReady.Poll(File)",native)
  self.assertNotIn("Species!=2",native)
  self.assertEqual(E.ROSTERS["aspen_all"],tuple("Tree_European_Aspen_01_"+v for v in "ABCD"))
  self.assertEqual(E.ROSTERS["spruce_all"],tuple("Tree_Norway_Spruce_01_"+v for v in "ABCD"))
if __name__=="__main__":unittest.main()
