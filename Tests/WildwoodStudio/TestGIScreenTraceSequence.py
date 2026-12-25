from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class GIScreen(unittest.TestCase):
 def test_only_final_gather_per_view_and_strict_scope(self):
  s=(ROOT/'WildwoodStudio/StudioLightingStudy.cpp').read_text(encoding='utf8')
  b=s.split('void ConfigureGIScreenTraceView',1)[1].split('bool SetTransportSequence',1)[0]
  for t in ('P.LumenFinalGatherScreenTraces=','P.LumenReflectionsScreenTraces;','GetNumLocalPlayers()!=1','GFrameCounter<TransportSequence.Start','ConfiguredFrame=GFrameCounter','EStereoscopicPass::eSSP_FULL','Family.ExposureSettings.bFixed','r.Lumen.ScreenProbeGather.ScreenTraces'):self.assertIn(t,b)
  for t in ('P.LumenReflectionsScreenTraces=','SetFog','SetIntensity','SetCVar','SaveConfig','AutoExposureBias='):self.assertNotIn(t,b)
  self.assertIn('WayfinderTest-Studio-Coverage-GIScreen-',s);self.assertIn('StudioReferenceVolume',s)
  self.assertIn('Family.FrameCounter!=TransportSequence.ConfiguredFrame',s)
 def test_native_renderer_readback(self):
  r=(ROOT/'Radiance/Raster.cpp').read_text(encoding='utf8')
  for t in ('void SetupView(FSceneViewFamily& Family,FSceneView& View) override','ConfigureGIScreenTraceView','P.LumenFinalGatherScreenTraces','P.LumenReflectionsScreenTraces','r.RayTracing.Geometry.InstancedStaticMeshes','r.Lumen.HardwareRayTracing.LightingMode','View->FinalPostProcessSettings'):self.assertIn(t,r)
  u=(ROOT/'UI/WayfinderStudioLightTransport.cpp').read_text(encoding='utf8')
  for t in ('GI?A.Mask!=31u:A.Mask!=ArmMasks[Arm]','!GI&&Arm>0&&Arm<7','A.ReflectionScreen!=B.ReflectionScreen','A.Bias!=B.Bias','A.ISM!=1','STUDIO_GI_SCREEN_SAMPLE','if(Arm==0&&!GI)'):self.assertIn(t,u)
if __name__=='__main__':unittest.main()
