from pathlib import Path
import unittest
from AstraShadowWitnessEvidence import inspect, SCENES
class Test(unittest.TestCase):
 def test_source(self):
  r=Path(__file__).parents[2]/'Source/UnwrittenLands/UI';s=(r/'WayfinderStudioCoverageReview.cpp').read_text(encoding='utf8');h=(r/'StudioAstraShadowWitness.h').read_text(encoding='utf8');
  self.assertIn('HanamiPreview02ArtCarpetBankApronScope()&&FParse::Param(Args,TEXT("StudioAstraShadowWitness"))',s);self.assertEqual(s.count('const auto S=AstraShadow('),3);self.assertIn('visual_caster_proven=0 light_changed=0 material_changed=0',h);self.assertNotIn('SetCastShadow',h);self.assertNotIn('SetVisibility',h);self.assertEqual(len(SCENES),3)
 def test_refuses_missing(self):
  with self.assertRaises(ValueError):inspect('',Path('.'))
if __name__=='__main__':unittest.main()
