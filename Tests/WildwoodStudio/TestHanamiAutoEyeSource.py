import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2];S=R/"Source/UnwrittenLands";W=S/"WildwoodStudio"
class AutoEye(unittest.TestCase):
 def test_scope_ordinary_denied(self):
  r=(W/"StudioRoute.h").read_text()
  for x in ("HanamiAutoEyeScope","-AutoEye-","HanamiAttendedPreviewRequested()","!FApp::IsUnattended()","StudioFixedEV=","StudioHanamiAutoEye=",'TEXT("StudioHanamiDenseLitter"),TEXT("StudioHanamiAutoEye")'):
   self.assertIn(x,r)
  s=(W/"StudioHanamiSpringFloorScope.h").read_text();self.assertIn("!HanamiAutoEyeScope(Args)&&",s);self.assertIn("-4.614979f",s)
 def test_actual_render_auto_not_fake_fixed(self):
  w=(W/"StudioLightingStudy.cpp").read_text();h=(W/"StudioHanamiCanonicalTransport.h").read_text();r=(S/"Radiance/Raster.cpp").read_text()
  self.assertIn("AutoEye&&(!HanamiAutoEyeScope",w);self.assertIn("if(!AutoEye){if(Canonical&&(!HasFixed",w)
  self.assertIn("!Observed.Fixed",h);self.assertIn("ReadAuto",h);self.assertIn("||Observed.Fixed",h)
  self.assertIn("FParse::Param(FCommandLine::Get(),TEXT(\"StudioHanamiAutoEye\"))&&!V.Family->ExposureSettings.bFixed",r)
  self.assertIn("GIScreenTraceSequenceRequested()||FParse::Param(FCommandLine::Get(),TEXT(\"StudioHanamiAutoEye\"))",r)
 def test_measurement_and_strict_capture(self):
  u=(S/"UI/WayfinderStudioCoverageReview.cpp").read_text()
  for x in ("ReadAuto(GFrameCounter","ReadStudioTransport(1,Sample)","Sample.Fixed||Sample.Mask!=31u","Sample.HardwareGI!=1","Sample.LightingMode!=0","Sample.PreviousExposure","Sample.PreviousLuminance","Sample.Scene.Mid","AutoEyeWindow.Reset()","AutoEyeWindow.Settled","STUDIO_HANAMI_AUTO_EYE_SAMPLE","STUDIO_HANAMI_AUTO_EYE_SETTLED","STUDIO_HANAMI_AUTO_EYE_TRANSPORT","STUDIO_HANAMI_CANONICAL_TRANSPORT","if(Depth&&PrimaryDepth)","StudioCoverageSeat(Nominal"):
   self.assertIn(x,u)
  h=(W/"StudioHanamiAutoEyeWindow.h").read_text()
  for x in ("Count=12","MinSpacing=.15","ExposureRatio=1.10","LuminanceRatio=1.20","s.Eye-s.Scene>10","std::log2(1./(E*Lmax))","Values.back().Time-Values.front().Time"):
   self.assertIn(x,h)
if __name__=="__main__":unittest.main()
