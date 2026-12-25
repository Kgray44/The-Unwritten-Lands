from pathlib import Path
import unittest
from HighlightContrastEvidence import measure_pixels
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class HighlightContrast(unittest.TestCase):
 def test_single_owner_change_guarded(self):
  s=(ROOT/'WildwoodStudio/StudioLightingStudy.cpp').read_text(encoding='utf8'); h=s.split('void ReviewHighlightContrast',1)[1].split('bool FStudioReferenceKey::Begin',1)[0]
  for needle in ('WITH_EDITOR && UE_BUILD_DEVELOPMENT','StudioHighlightContrastWitness','StudioHighlightContrastTrial','PrivateReadback','WildwoodStudioCoverage','!FParse::Param(Args,TEXT("StudioMaterialMatched"))','StudioGroundWeightsA','StudioGroundWeightsB','StudioFixedEV=','TransportMode!=TEXT("baseline")','IsHDRViewport()','ELocalExposureMethod::Bilateral','!P.LocalExposureHighlightContrastCurve','!P.LocalExposureShadowContrastCurve','Before,.60f','P.LocalExposureShadowContrastScale,.73f','if(Trial&&Exact)P.LocalExposureHighlightContrastScale=.85f'):
   self.assertIn(needle,h)
  for forbidden in ('P.AutoExposureBias=','P.LocalExposureShadowContrastScale=','SetIntensity(','SetFog','ColorSaturation','SaveConfig(','SetWithCurrentPriority'):
   self.assertNotIn(forbidden,h)
  l=(ROOT/'UI/WayfinderLens.cpp').read_text(); self.assertLess(l.index('FieldVideo::Camera(Grade'),l.index('ReviewHighlightContrast(*PC,View,WalkingLens)'))
 def test_chroma_hue_black_and_clip_independent(self):
  v=measure_pixels([(0,0,0)]*128+[(40,120,40)]*256+[(255,255,255)]*128)
  self.assertEqual(v['near_black_fraction'],.25);self.assertEqual(v['near_white_fraction'],.25);self.assertEqual(v['any_channel_clipping_fraction'],.25)
  self.assertAlmostEqual(v['encoded_hue_chroma_weighted_deg'],120.); self.assertGreater(v['encoded_local_range_p90_p10'],.99)
 def test_tiny_roi_rejected(self):
  with self.assertRaises(ValueError):measure_pixels([(30,60,30)]*127)
if __name__=='__main__':unittest.main()
