import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
def read(p):return (R/'Source/UnwrittenLands'/p).read_text()
class CanonicalTransport(unittest.TestCase):
 def test_real_leased_camera_only(self):
  s=read('WildwoodStudio/StudioLightingStudy.cpp')
  a=s.split('bool ConfigureLightTransport',1)[1].split('void ReviewHighlightContrast',1)[0]
  for x in ['PC->GetViewTarget()!=PC->GetPawn()','StudioHanamiCanonicalEye','!ProjectEnabled(&World)','!PrivateReadback(World)','Sequential||Mode!=TEXT("baseline")','!CanonicalTransport::Matches(*PC,Family)','Canonical&&(!HasFixed','Family.ExposureSettings.bFixed)return false']:
   self.assertIn(x,a)
  lease=read('WildwoodStudio/StudioHanamiCanonicalTransport.h')
  for x in ['const APlayerCameraManager* Manager=PC.PlayerCameraManager.Get();','Controller.Get()!=&PC','PC.GetViewTarget()!=Eye','Eye->GetWorld()!=PC.GetWorld()','V.ViewLocation,Eye->GetActorLocation()','V.ViewLocation,Manager->GetCameraLocation()','!Observed.Frame','Frame-Observed.Frame>8','Observed.EV,-4.614979']:
   self.assertIn(x,lease)
 def test_actual_render_before_each_capture(self):
  s=read('Radiance/Raster.cpp')
  self.assertIn('StudioTransport&&CanonicalTransportFrame&&V.Family->ExposureSettings.bFixed',s)
  self.assertIn('WildwoodStudio::CanonicalTransport::Publish(V)',s)
  self.assertIn('if(StudioTransport&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPrimaryDepth")))HanamiDepthQueue.Observe(Graph,V)',s)
  ui=read('UI/WayfinderStudioCoverageReview.cpp')
  a=ui.split('if(Stage==5){',1)[1].split('if(Stage==6){',1)[0]
  self.assertLess(a.index('CanonicalTransport::Read('),a.index('STUDIO_MIXED_WALK_SHOT'))
  self.assertLess(a.index('STUDIO_HANAMI_CANONICAL_TRANSPORT'),a.index('FScreenshotRequest::RequestScreenshot'))
  self.assertIn('CanonicalTransport::Bind(*PC,*Camera)',ui)
  self.assertIn('CanonicalTransport::Clear();if(auto* Camera',ui)
  parser=(R/'Tests/WildwoodStudio/HanamiCanonicalEyeEvidence.py').read_text()
  self.assertIn('set(transport)==set(shots)',parser)
  self.assertIn('request==int(shot["frame"])',parser)
if __name__=='__main__':unittest.main()
