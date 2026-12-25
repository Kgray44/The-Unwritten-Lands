from pathlib import Path
import unittest
import GIScreenTraceShadedEvidence as E
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class GIShaded(unittest.TestCase):
 def test_actual_separate_scope_and_real_owner(self):
  u=(ROOT/'UI/WayfinderStudioLightTransport.cpp').read_text(encoding='utf8')
  for t in ('StudioGIShadedStudy','GIScreenShadedStudyEnabled','ProvinceFirstPerson','FirstPersonWalk','RestoreView','Avoid.Num()>=4','MeasureStudioSkyAt','GroundSky.Fraction<=.25','Radiance::SampleForest()','Mid<=.0025f','High<=.06f','Ground<=.012f','STUDIO_GI_SHADE_ADMITTED','ShadedSamples=120','ShadedSettleSeconds=12.','ShadedSettleFrames=720','ShadedArmMaxSeconds=90.','ShadedSampleSeconds=.205','ShadedSampleFrames=12','STUDIO_GI_SHADED_SAMPLE_TIME','Site->WindAt','GIShadeArm%dStart','GIShadeArm%dEnd','GFrameCounter+240'):
   self.assertIn(t,u)
  s=(ROOT/'WildwoodStudio/StudioLightingStudy.cpp').read_text(encoding='utf8');self.assertIn('WayfinderTest-Studio-Coverage-GIScreen-Shaded-',s)
  q=(ROOT/'WildwoodStudio/StudioSkyVisibility.h').read_text(encoding='utf8');self.assertIn('SCS_SceneDepth',q);self.assertIn('Sky/Total,Near30/Total,Rays',q)
  self.assertNotIn('SetWind',u);self.assertNotIn('SetFogDensity',u);self.assertNotIn('SaveConfig(',u)
 def test_parser_requires_120_not_12(self):
  self.assertIn('samples=120',E.C.pattern);self.assertNotIn('samples=12 ',E.C.pattern)
  src=Path(E.__file__).read_text(encoding='utf8')
  for t in ('len(samples)==len(g)==600','scene>=start+719','scene-previous_scene>=12','elapsed[-1]-elapsed[0]>=24.','.85<=v<=1.15','block_stable','light_stable','wind_stable','revision={commit}'):
   self.assertIn(t,src)
if __name__=='__main__':unittest.main()
