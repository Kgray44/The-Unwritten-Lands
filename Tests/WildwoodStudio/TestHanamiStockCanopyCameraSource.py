from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class StockCanopyCamera(unittest.TestCase):
 def test_real_camera_owner(self):
  s=(R/"UI/WayfinderLens.cpp").read_text();k=s[s.index("if(WalkingLens&&OnPawn&&Eligible&&WildwoodStudio::HanamiPreview02StockCanopyCamera()") : s.index("if (Sun > 0.f")]
  for x in ("!UFreeGazeCamera::Find(PC)","USpringArmComponent", "Arm->ProbeChannel", "SweepSingleByChannel", "!Physical.bStartPenetrating", "View.Location=Candidate", "aim_unchanged=1 fov_unchanged=1 foliage_hidden=0"):
   self.assertIn(x,k)
  self.assertNotIn("HiddenActors",k);self.assertNotIn("View.Rotation=",k);self.assertNotIn("View.FOV=",k)
 def test_actual_native_source_only(self):
  s=(R/"WildwoodStudio/StudioWorld.cpp").read_text();k=s[s.index("bool WildwoodStudio::HanamiKnownWoodCameraClamp"):s.index("bool WildwoodStudio::HanamiActualForestEyeCover")];self.assertIn("GetInstanceTransform",k);self.assertIn("GetBounds().GetBox",k);self.assertIn("source_bounds_only=1 full_crown_clearance=0",k);self.assertIn("upper_triangle_hit_claim=0",k)
 def test_only_haf_fixture(self):
  s=(R/"WildwoodStudio/StudioHanamiPreview02Native.cpp").read_text();self.assertIn('Seen.Contains(TEXT("studiohanamipreview02stockcanopycamera"))&&!HumanAirNamed',s)
if __name__=='__main__':unittest.main()
