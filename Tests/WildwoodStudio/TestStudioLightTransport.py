from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class LightTransport(unittest.TestCase):
 def setUp(self):
  self.s=(ROOT/"WildwoodStudio/StudioLightingStudy.cpp").read_text(encoding="utf8")
  self.r=(ROOT/"Radiance/Raster.cpp").read_text(encoding="utf8")
 def test_view_family_only_and_guarded(self):
  body=self.s.split("bool ConfigureLightTransport",1)[1].split("bool FStudioReferenceKey::Begin",1)[0]
  for t in ("PrivateReadback(World)","!Family.bIsMainViewFamily","Family.Views.Num()!=1","Family.Scene!=World.Scene","Family.RenderTarget!=World.GetGameViewport()->Viewport","Family.bIsHDR","PC->GetViewTarget()!=PC->GetPawn()","LexTryParseString(FixedEV,*FixedText)","Family.ExposureSettings.bFixed)return false","Flags.SetDirectLighting(false)","Flags.SetLumenGlobalIllumination(false)","Flags.SetSkyLighting(false)","Flags.SetFog(false)","Family.ExposureSettings.FixedEV100=FixedEV","STUDIO_TRANSPORT_FAMILY"):
   self.assertIn(t,body)
  for t in ("SetIntensity(","SetFogDensity(","SetCVar", "SaveConfig(","ColorSaturation", "AutoExposureBias="):
   self.assertNotIn(t,body)
 def test_independent_volume_and_existing_policy(self):
  b=self.s.split('if(LocalPlayable||FParse::Param(FCommandLine::Get(),TEXT("StudioReferenceVolume")))',1)[1].split('if(!FParse::Param(FCommandLine::Get(),TEXT("StudioReferenceKey")))',1)[0]
  for t in ('CVar(TEXT("r.Fog"))<=0.f','CVar(TEXT("r.VolumetricFog"))<=0.f','RadianceShafts','NoRadianceForest','Fog->GetWorld()!=&World','!Fog->ShouldRender()','!Sun->bCastVolumetricShadow','if(!WasEnabled)Fog->SetVolumetricFog(true)','VolumeActive=!WasEnabled&&Fog->bEnableVolumetricFog'):
   self.assertIn(t,b)
  self.assertNotIn('SetFogDensity',b); self.assertNotIn('SetVolumetricFogExtinctionScale',b)
  self.assertIn('if(VolumeActive&&IsInGameThread())',self.s)
  self.assertIn('Fog->SetVolumetricFog(false)',self.s)
 def test_scene_color_and_meter_are_not_camera_cache(self):
  for t in ('BeginRenderViewFamily','ENQUEUE_RENDER_COMMAND(SubmitStudioTransport)','TransportFrame==Family.FrameCounter','TransportScene==Family.Scene','TransportTarget==Family.RenderTarget','MatchesTransport(*V.Family)','Meter.Observe(Graph,V,LanternReadback || StudioTransport','View->FinalPostProcessSettings','View->State->GetPreExposure()','View->GetLastEyeAdaptationExposure()','View->GetLastAverageSceneLuminance()','STUDIO_TRANSPORT_SCENE','S.Frame>TransportLastSample','S.Pre'):
   self.assertIn(t,self.r)
if __name__=="__main__":unittest.main()
