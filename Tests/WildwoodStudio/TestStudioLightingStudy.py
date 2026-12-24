from pathlib import Path
import unittest
P=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class LightingStudy(unittest.TestCase):
 def setUp(self):self.s=(P/"StudioLightingStudy.cpp").read_text(encoding="utf8")
 def test_private_only_and_authored_values(self):
  for t in ("Visiting(&World)","WildwoodStudioReview","RenderOffscreen","WaymarkTest","StudioLightingReadback","WayfinderTest-Studio-","D:/UnwrittenLands/Tests","StudioReferenceKey","ReferenceKelvin=4750.f","ReferenceIntensity=9.6f","ReferenceSky=1.15f","ReferenceAngle(-31.,142.,0.)","SLS_CapturedScene"):
   self.assertIn(t,self.s)
  begin=self.s.split("bool FStudioReferenceKey::Begin",1)[1].split("void FStudioReferenceKey::Read",1)[0]
  self.assertLess(begin.index("if(!Diagnostic&&!LocalPlayable)return true;"),begin.index("Sun->SetWorldRotation"))
  self.assertLess(begin.index('if(!FParse::Param(FCommandLine::Get(),TEXT("StudioReferenceKey")))return true;'),begin.index("Sun->SetWorldRotation"))
  self.assertIn("B.Angle=ReferenceAngle",begin)
  self.assertIn("B.SkyIntensity=ReferenceSky",begin)
  for forbidden in ("SetFogDensity","SetVolumetricScatteringIntensity","AutoExposureBias=","ColorSaturation","SetIndirectLightingIntensity","SetCastShadow","SetWithCurrentPriority","NewObject","SpawnActor"):
   self.assertNotIn(forbidden,begin)
 def test_readback_and_reversal(self):
  rd=self.s.split("void FStudioReferenceKey::Read",1)[1].split("void FStudioReferenceKey::End",1)[0]
  for t in ("STUDIO_LIGHT_STAGE","STUDIO_LIGHT_KEY","STUDIO_LIGHT_SKY","STUDIO_LIGHT_FOG","STUDIO_LIGHT_CAMERA","STUDIO_LIGHT_MAT","STUDIO_LIGHT_SSS","GetCameraCacheView()","HasShadingModel(MSM_TwoSidedFoliage)","GetAllVectorParameterInfo","GetVectorParameterValue","IsRegistered()"):
   self.assertIn(t,rd)
  self.assertNotIn("LoadObject",rd)
  end=self.s.split("void FStudioReferenceKey::End",1)[1]
  for t in ("ReferenceStillOwned(B)","B.Angle=OriginalAngle","B.SkyIntensity=OriginalSky","OriginalActualAngle","OriginalActualIntensity","OriginalActualSky","SetRealTimeCaptureEnabled(false)"):
   self.assertIn(t,end)
if __name__=="__main__":unittest.main()
