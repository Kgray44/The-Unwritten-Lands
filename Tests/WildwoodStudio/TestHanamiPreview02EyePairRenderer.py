from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]; R=ROOT/'Source/UnwrittenLands/Radiance/Raster.cpp';UI=ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp'
class Tests(unittest.TestCase):
 def test_typed_populates_actual_renderer_fields(self):
  s=R.read_text(encoding='utf-8-sig');gate='if(WildwoodStudio::GIScreenTraceSequenceRequested()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiAutoEye"))||WildwoodStudio::HanamiPreview02EyePair())';self.assertEqual(s.count(gate),1);block=s.split(gate,1)[1].split('if(S.Frame&&',1)[0]
  for x in ('A.HardwareGI=ReadInt','A.VSM=ReadInt','A.LightingMode=ReadInt','A.RayTracing=ReadInt','A.ExposureMethod=int32(P.AutoExposureMethod)','A.Highlight=P.LocalExposureHighlightContrastScale','A.Shadow=P.LocalExposureShadowContrastScale'):self.assertIn(x,block)
  self.assertIn('Out.Epoch==ExpectedEpoch',s)
 def test_exact_no_gate_weakening(self):
  s=UI.read_text(encoding='utf-8-sig');start=s.index('if(Pair&&(Sample.EyeFrame<WildwoodStudio::Preview02EyePairState.Start');end=s.index('if(!AutoEyeWindow.Add(',start);block=s[start:end]
  for x in ('Sample.Mask!=31u','Sample.Fixed','Sample.HardwareGI!=1','Sample.VSM!=1','Sample.LightingMode!=0','Sample.RayTracing!=1','Sample.ExposureMethod!=int32(AEM_Histogram)','Sample.ExposureMethod!=int32(AEM_Basic)','!FMath::IsNearlyEqual(Sample.Highlight,.60f,.0001f)','!FMath::IsNearlyEqual(Sample.Shadow,.73f,.0001f)','STUDIO_HANAMI_AUTO_EYE_POLICY_HOLD','return Abort(TEXT("actual automatic exposure renderer/lens policy changed"))'):self.assertIn(x,block)
  self.assertIn('ReadStudioTransport(Pair?WildwoodStudio::Preview02EyePairState.Epoch:1,Sample)',s)
if __name__=='__main__':unittest.main()
