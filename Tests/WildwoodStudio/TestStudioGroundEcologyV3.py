import math,random,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/"Tools/Verdant/Studio"))
import StudioGroundMaterial as v1,StudioGroundEcology as v2,StudioGroundEcologyV3 as v3
class TestV3(unittest.TestCase):
 def test_exact_anchor_retains_v1(self):
    h=(.17,.82,.23,.41,.65,.8);m,c,r,e=.993,.902,0,.028
    w=v3.role_weights(m,c,r,e,-56,-104,h)
    self.assertEqual(w,v1.height_weights(v1.coverage(m,c,r,e),h[:5])+(0.,))
 def test_moss_clusters_not_uniform_desaturation(self):
    h=[.5]*6;w=[v3.role_weights(.993,.902,0,.028,-56+x*.5,-104+y*.5,h) for x in range(-16,17) for y in range(-16,17)]
    self.assertGreater(sum(a[5]>.70 for a in w)/len(w),.05)
    self.assertGreater(sum(a[5]==0 for a in w)/len(w),.65)
    self.assertGreater(sum(a[1] for a in w)/len(w),.80)
 def test_habitat_bounds_and_rock(self):
    rng=random.Random(9)
    for i in range(2000):
      m,c,r,e=[rng.random() for j in range(4)];x,y=[rng.uniform(-400,400) for j in range(2)];h=[rng.random() for j in range(6)]
      w=v3.role_weights(m,c,r,e,x,y,h)
      self.assertTrue(all(math.isfinite(a) and 0<=a<=1 for a in w));self.assertAlmostEqual(sum(w),1)
      if m<=.55 or c<=.4:self.assertEqual(w[5],0)
      if e<=.36 or m>=.55 or r<=.2:
        base=v1.height_weights(v1.coverage(m,c,r,e),h[:5]);self.assertAlmostEqual(w[4],base[4]*(1-w[5]))
 def test_source_contract(self):
    h=v3.HLSL
    self.assertIn("MossLitterW*=max(.08",h);self.assertIn("GreenMossW=greenPatch",h)
    self.assertIn("StudioWeightDebug>.5",h);self.assertIn("StudioWeightDebug>1.5",h)
    self.assertNotIn("MossLitterW*=clamp",h)
    source=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp").read_text()
    self.assertIn("private_ecology_v3_weight_A",source);self.assertIn("bV2&&bV3",source)
    self.assertIn('TEXT("RenderOffscreen")',source);self.assertIn('TEXT("StudioGroundEcologyV3")',source)
    author=(ROOT/"Tools/Verdant/Studio/NativeStudioGroundEcologyV3.py").read_text(encoding="utf-8-sig");compile(author,"native-author","exec")
if __name__=="__main__":unittest.main()
