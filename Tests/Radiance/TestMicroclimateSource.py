from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class MicroclimateSource(unittest.TestCase):
 def test_actual_owner_no_global_or_camera_write(self):
  n=(ROOT/'WildwoodStudio/StudioMicroclimateNative.h').read_text(encoding='utf8')
  for token in ('SampleEnvironment(P)','SampleAtmosphere(P,C)','Atmosphere::HeatFactor','Air.HumidityAvailable','Air.TemperatureAvailable','Air.CanopyAvailable','TObjectIterator<ULocalFogVolumeComponent>','Existing->bEnableVolumetricFog','r.LocalFogVolume.RenderIntoVolumetricFog','GetBaseVolumeSize()','SetFogEmissive(FLinearColor::Black)','STUDIO_MICROCLIMATE_PLAN','camera_follow=0','Isle.GetActorTransform()'):
   self.assertIn(token,n)
  for token in ('GetPlayerCamera','GetFirstPlayerController','SetFogDensity','SetIntensity(','SetVolumetricFog','SetWithCurrentPriority','SetCVar'):
   self.assertNotIn(token,n)
 def test_shared_reference_volume_lease(self):
  n=(ROOT/'WildwoodStudio/StudioMicroclimateNative.h').read_text(encoding='utf8')
  lighting=(ROOT/'WildwoodStudio/StudioLightingStudy.cpp').read_text(encoding='utf8')
  world=(ROOT/'WildwoodStudio/StudioWorld.cpp').read_text(encoding='utf8')
  self.assertIn('!FParse::Param(Args,TEXT("StudioReferenceVolume"))',n)
  self.assertIn('FParse::Value(Args,TEXT("StudioReferenceVolume="),Value)',n)
  self.assertIn('!FParse::Param(Args,TEXT("StudioLightingReadback"))',n)
  self.assertIn('LocalPreviewRequested()',n)
  forbidden=n.split('for(const TCHAR* Flag:',1)[1].split('return false;',1)[0]
  self.assertNotIn('StudioReferenceVolume',forbidden)
  for flag in ('StudioReferenceKey','StudioReferenceGrade','StudioDirectKeyTrial','StudioTransportSequence','RadianceShafts'):
   self.assertIn(flag,forbidden)
  self.assertIn('if(LocalPlayable||FParse::Param(FCommandLine::Get(),TEXT("StudioReferenceVolume")))',lighting)
  self.assertIn('if(!WasEnabled)Fog->SetVolumetricFog(true);',lighting)
  self.assertLess(world.index('Run.Lighting.Begin('),world.index('Run.Microclimate.Begin('))
  self.assertIn('center_world_cm=',n)
  self.assertNotIn('SetVolumetricFog',n)
 def test_scope_and_teardown(self):
  w=(ROOT/'WildwoodStudio/StudioWorld.cpp').read_text(encoding='utf8')
  self.assertIn('Run.Microclimate.Begin(*this,Mist.Get())',w)
  self.assertIn('if(Run.Microclimate.Enabled)',w)
  self.assertIn('PhysicalSite(Run,X,Y)',w)
  self.assertIn('StudioRun->Microclimate.End(*this)',w)
  r=(ROOT/'WildwoodStudio/StudioRoute.h').read_text(encoding='utf8')
  self.assertIn('TEXT("StudioMicroclimateFogTrial")',r)
  self.assertIn('FParse::Value(Args,TEXT("StudioMicroclimateFogTrial="),Value)',r)
if __name__=='__main__':unittest.main()
