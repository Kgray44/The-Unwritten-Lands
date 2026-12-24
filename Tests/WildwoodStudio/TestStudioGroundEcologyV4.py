import math,random,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/"Tools/Verdant/Studio"))
import StudioGroundMaterial as v1,StudioGroundEcologyV3 as v3,StudioGroundEcologyV4 as v4
class TestV4(unittest.TestCase):
 def test_interrupted_colonies_preserve_litter(self):
    old=[];new=[]
    for i in range(81):
      for j in range(81):
        x,y=-4+i*.1,180+j*.1
        args=(.954,.876,.034,.103,x,y,(.3,.337,.388,.212,.5,.45))
        old.append(v3.role_weights(*args));new.append(v4.role_weights(*args))
    self.assertGreater(max(a[5] for a in old),.75)
    self.assertLessEqual(max(a[5] for a in new),.48)
    self.assertGreater(max(a[5] for a in new),.16)
    self.assertGreater(sum(a[5]==0 for a in new)/len(new),.50)
    self.assertLess(sum(a[5] for a in new)/len(new),.06)
    self.assertGreater(sum(a[1] for a in new)/len(new),sum(a[1] for a in old)/len(old))
 def test_height_relief(self):
    points=[(i*.2,184+j*.2) for i in range(-20,21) for j in range(-20,21)]
    low=(.4,.255,.318,.161,.4,.4);high=(.4,.624,.635,.384,.4,.4)
    for x,y in points:
      a=v4.role_weights(.954,.876,0,.103,x,y,low)
      b=v4.role_weights(.954,.876,0,.103,x,y,high)
      self.assertLessEqual(b[5],a[5]+1e-10)
      self.assertLessEqual(b[5],.05)
 def test_bounds_and_original_dry_rock(self):
    r=random.Random(51)
    for _ in range(2000):
      m,c,o,e=[r.random() for j in range(4)];x,y=[r.uniform(-400,400) for j in range(2)];h=[r.random() for j in range(6)]
      w=v4.role_weights(m,c,o,e,x,y,h)
      self.assertTrue(all(math.isfinite(a) and 0<=a<=1 for a in w));self.assertAlmostEqual(sum(w),1)
      if m<=.55 or c<=.4:self.assertEqual(w,v3.role_weights(m,c,o,e,x,y,h))
      if w[5]==0 and m>=.55:
        self.assertEqual(w,v1.height_weights(v1.coverage(m,c,o,e),h[:5])+(0.,))
 def test_source_graph(self):
    self.assertEqual(v4.TILE_METRES,v3.TILE_METRES)
    self.assertIn("clamp(StudioGreenMossMax,0.,.48)",v4.HLSL)
    self.assertIn("raisedLitter",v4.HLSL);self.assertIn("GreenMossN*GreenMossW",v4.HLSL);self.assertIn("GreenMossP.r*GreenMossW",v4.HLSL)
    self.assertIn("StudioWeightDebug>1.5",v4.HLSL)
    self.assertNotIn("WorldPositionOffset",v4.HLSL)
if __name__=="__main__":unittest.main()
