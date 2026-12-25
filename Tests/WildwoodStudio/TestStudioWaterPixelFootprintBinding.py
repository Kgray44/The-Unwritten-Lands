"""Source guard: V6 changes shader selection only; ordinary V5 and weather owner remain."""
import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
FLAG='TEXT("WildwoodStudioWaterPixelFootprintTrial")'
V5='TEXT("WildwoodStudioWaterLocalAirSpectrumTrial")'
PATH='TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPixelFootprint.M_WildwoodStudioInlandWaterPixelFootprint")'
def source(name):return (R/name).read_text(encoding='utf8')
class Binding(unittest.TestCase):
 def test_exact_native_binding_and_readback(self):
  w=source('WildwoodStudio/StudioWorld.cpp')
  self.assertEqual(w.count(PATH),2)
  self.assertIn('WaterPixelFootprintTrial?'+PATH+':WaterLocalAirSpectrumTrial?',w)
  self.assertIn('WaterPixelFootprintRead?'+PATH+':WaterLocalAirSpectrumRead?',w)
  self.assertIn('if(WaterPixelFootprintTrial&&(WaterLocalAirV4Trial||WaterLocalAirSpectrumTrial))return false;',w)
  self.assertIn('int(WaterOpticsV3Trial)+int(WaterLocalAirTrial)>1',w)
  self.assertIn('SurfaceWind::WitnessScope(GetWorld(),HasAuthority())||WildwoodStudio::LocalPreviewRequested()',w)
  self.assertIn('!StudioWaterMaterial->GetShadingModels().HasShadingModel(MSM_SingleLayerWater)',w)
  self.assertIn('Run.LocalAirTrial=true',w)
  self.assertIn('StudioRun->LocalAirTexture.Readback(*StreamWater,ServerClock,Stage)',w)
  self.assertIn('Jet==FLinearColor(0.f,0.f,0.f,0.f)&&RunoffRead==0.f&&SwellRead==0.f&&SwashRead==0.f',w)
 def test_private_route_and_mutual_exclusion(self):
  ui=source('UI/WayfinderStudioCoverageReview.cpp');native=source('WildwoodStudio/StudioControlledGustFrontNative.h')
  for x in (ui,native):self.assertIn('FParse::Param(Args,'+V5+')==FParse::Param(Args,'+FLAG+')',x)
  self.assertIn('if(LocalV5&&LocalV6)return false;',ui)
  self.assertIn('LocalSpectrum!=LocalAirWitness',ui)
  self.assertIn('WayfinderTest-Studio-Coverage-WaterAB-GustSeries-',native)
  for rel in ('StudioRoute.h','StudioBermudaTrialNative.cpp','StudioGroundNative.cpp','StudioShrubOpticalNative.cpp'):
   self.assertIn(V5+','+FLAG,source('WildwoodStudio/'+rel))
 def test_actual_owner_no_extra_wind(self):
  w=source('Island.cpp')
  self.assertIn('||FParse::Param(FCommandLine::Get(),'+FLAG+')',w)
  self.assertIn('if (!WeatherApplied || AppliedWind!=Vector) StreamWater->SetVectorParameterValue(TEXT("WindVelocity"),Vector);',w)
if __name__=='__main__':unittest.main()
