import unittest
from pathlib import Path
r=Path(__file__).resolve().parents[2]
ui=(r/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text()
world=(r/"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp").read_text()
route=(r/"Source/UnwrittenLands/WildwoodStudio/StudioRoute.h").read_text()
class Source(unittest.TestCase):
 def test_admission_and_restore(self):
    self.assertIn('StudioGroundTransmissionWitness',route)
    self.assertIn('GroundTransmission&&(!GroundMacro||!GroundMotion||WildwoodStudio::LocalPreviewRequested()',ui)
    self.assertIn('RestoreTransmissionView();RestoreMotionFov();RestoreMotionWind()',ui)
    self.assertIn('VP->GetCurrentBufferVisualizationMode()!=FName(TransmissionBuffers[TransmissionArm])',ui)
 def test_actual_targets_and_identity(self):
    for sid in ('eb21d94886ba946f','665a67b552c794ad','3a15379f686eec2d'):self.assertIn(sid,ui)
    self.assertIn('GroundTransmission&&TargetIndex==2?3:TargetIndex',ui)
    self.assertIn('Item->StaticIndex,Pose,true',world)
    self.assertIn('Batch->GetMaterial(0)',world)
    self.assertIn('GetStaticMesh()->GetMaterial(0)',world)
    self.assertIn('optical_identity=0',ui)
 def test_matched_channels_and_camera(self):
    self.assertIn('TEXT("Lit"),TEXT("BaseColor"),TEXT("ShadingModel"),TEXT("SubsurfaceColor")',ui)
    self.assertIn('matched camera drifted',ui)
    self.assertIn('actual sun/sky/fog/rain/lens state changed',ui)
    self.assertIn('Corner<8',ui)
    self.assertIn('!GroundTransmission,false',ui)
if __name__=='__main__':unittest.main()
