import sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from StudioHanamiGroundAntiRepeat3m import HLSL
class T(unittest.TestCase):
 def test_only_four_source_roles(self):
  self.assertEqual(HLSL.count('repeatField.sample3('),12);self.assertLess(HLSL.index('struct HanamiRepeat'),HLSL.index('float2 MossLitterUV='));self.assertIn('MossLitterUV=UV0*0.666444518',HLSL);self.assertIn('RockUV=UV0*0.666666667',HLSL);self.assertIn('MeadowUV=UV0*1.428571429',HLSL);self.assertIn('float3(MossLitterW,RockW,saturate(1.-MossLitterW-RockW))',HLSL)
 def test_restore_and_scope(self):
  w=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text();self.assertIn('TerrainRoleSetFrame+4',w);self.assertIn('StudioWeightDebug"),0.f',w);self.assertIn('visual_claim=0 release=0',w)
  n=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text();self.assertIn('antirepeat3m_rich_raw_only',n)
if __name__=='__main__':unittest.main()
