import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class ShoulderSource(unittest.TestCase):
 def test_source_status(self):
  s=(R/"WildwoodStudio/StudioWorld.cpp").read_text();h=(R/"WildwoodStudio/StudioHanamiKnownWoodCamera.h").read_text()
  self.assertIn("FHanamiKnownWoodCameraWitness* Witness=nullptr",h)
  self.assertIn("Witness->Complete=true;Witness->KnownHit=Hit;Witness->StartsInside=StartsInside",s)
  self.assertIn("if(SafeCm<80.){if(Witness){Witness->RejectedBelowBodyMinimum=true;Witness->RejectedSafeCm=SafeCm;}return false;}",s)
 def test_actual_physical_and_scope(self):
  s=(R/"UI/WayfinderLens.cpp").read_text();a=s.index("const bool ShoulderTrial=");b=s.index("if (Sun > 0.f",a);s=s[s.index("void ApplyStockShoulderTrial("):s.index("bool UWayfinderLens::ModifyCamera")]+s[a:b]
  for x in ("HanamiPreview02ArtSurfaceRiparianScope()","StudioHanamiPreview02StockShoulderCamera","!UFreeGazeCamera::Find(PC)","FVector::Distance(Pivot,C)<80.","CapsuleClear(C)","CandidateWitness.Complete","CandidateWitness.KnownHit","Arm->ProbeChannel","OverlapBlockingTestByChannel","VerifiedTransition","MotionWitness.KnownHit","ShoulderReleaseSeconds","aim_unchanged","fov_unchanged","pawn_unchanged","foliage_hidden=0","full_crown_clearance=0"):
   self.assertIn(x,s)
  for x in ("SetActorLocation","SetControlRotation","SetHidden","View.Rotation=","View.FOV=","SetWorldLocation"):
   self.assertNotIn(x,s)
if __name__=="__main__":unittest.main()
