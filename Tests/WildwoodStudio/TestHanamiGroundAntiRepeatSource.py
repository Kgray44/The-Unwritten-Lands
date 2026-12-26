import sys,unittest,math
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from StudioHanamiGroundAntiRepeat import HLSL,patch_weights
class T(unittest.TestCase):
 def test_partition(self):
  for x in range(-15,15):
   for y in range(-15,15):
    nodes,w=patch_weights((x*.7,y*.63));self.assertAlmostEqual(sum(w),1);self.assertTrue(min(w)>=0)
  for p in ((3,3),(6,2),(-6,-2)):
   a=dict(zip(*patch_weights((p[0]-1e-8,p[1]))));b=dict(zip(*patch_weights((p[0]+1e-8,p[1]))));self.assertLess(max(abs(a.get(k,0)-b.get(k,0))for k in set(a)|set(b)),1e-6)
 def test_source_scale_and_scope(self):
  self.assertIn('MeadowUV=UV0*1.428571429',HLSL);self.assertIn('SpringCoverUV=UV0*0.952380952',HLSL)
  self.assertEqual(HLSL.count('repeatField.sample3('),6);self.assertIn('saturate(StudioAntiRepeatActive)*saturate(StudioFarSubstrateActive)',HLSL)
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text();self.assertIn('antirepeat_rich_raw_only',s)
if __name__=='__main__':unittest.main()
