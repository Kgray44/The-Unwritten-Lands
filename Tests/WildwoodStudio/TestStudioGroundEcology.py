import math,sys,unittest,json
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/"Tools/Verdant/Studio"))
from StudioGroundEcology import coverage,height_weights,patch,HLSL,LAYERS,TILE_METRES
from StudioGroundMaterial import coverage as old
class GroundEcology(unittest.TestCase):
 def test_actual_wet_anchor_old_dominance_and_new_coherent_patches(self):
  self.assertGreater(old(.999,.898,0,.047)[1],.98)
  predicted=[coverage(.999,.898,0,.047,-72+x,-96+y) for x in range(-8,9) for y in range(-8,9)]
  avg=[sum(v[i] for v in predicted)/len(predicted) for i in range(6)]
  self.assertAlmostEqual(avg[5],.39058423,places=6);self.assertLess(avg[1],.18);self.assertGreater(avg[0]+avg[2],.44)
  self.assertGreater(max(v[5] for v in predicted)-min(v[5] for v in predicted),.4)
 def test_normalized_signed_habitat_and_rock_priority(self):
  for x in range(-31,32,3):
   for y in range(-29,30,3):
    self.assertLess(abs(patch(x,y)-patch(x+.001,y)),.01)
    for args in ((0.,0.,0.,1.),(.999,.898,0.,.047),(.6,.8,1.,1.),(.5,.3,.2,.7)):
     w=coverage(*args,x,y);self.assertTrue(all(0<=v<=1 for v in w));self.assertAlmostEqual(sum(w),1.)
     self.assertLessEqual(w[1],.18);self.assertLessEqual(w[5],.60)
     h=height_weights(w,(0,1,.5,.2,.8,.99));self.assertAlmostEqual(sum(h),1.);self.assertTrue(all(v>=0 for v in h))
  self.assertEqual(coverage(0,0,1,1,0,0)[4],1.);self.assertEqual(coverage(0,1,0,0,0,0)[5],0.)
  self.assertEqual(coverage(1,1,1,1,0,0,0), (1.,0.,0.,0.,0.,0.))
 def test_source_author_and_runtime_not_tint(self):
  self.assertEqual(TILE_METRES["GreenMoss"],.45);self.assertEqual(len(LAYERS),6)
  p=R/"Tools/Verdant/Studio";source=json.loads((p/"StudioGroundEcologySource.json").read_text())
  self.assertEqual(source["asset"],"Moss001");self.assertEqual(source["license"],"CC0-1.0");self.assertGreater(source["raw_color_statistics_256_box"]["green_dominant_fraction"],.27)
  for t in ("GreenMossBase.SampleGrad","MossLitterBase.SampleGrad","SoilBase.SampleGrad","clamp(StudioMixedLitterMax,0.,.18)",".65,1.35","P1N","P2N","return saturate(base*wetDiffuse)"):
   self.assertIn(t,HLSL)
  self.assertNotIn("saturate(base*float3",HLSL);self.assertNotIn("ColorGamma",HLSL)
  a=(p/"AuthorStudioGroundEcology.py").read_text();fresh=(p/"VerifyStudioGroundEcology.py").read_text();native=(R/"Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp").read_text()
  for t in ("UNWRITTEN_STUDIO_GROUND_ECOLOGY_AUTHOR","WildwoodStudioGroundEcologyAuthor-","replace_existing=False","sha(root/item[","assert len(actual)==18","EcologyV2"):
   self.assertIn(t,a)
  self.assertIn("flip_green_channel",fresh);self.assertIn("StudioGroundEcologyV2",native);self.assertIn("T_Moss001Normal",native)
if __name__=="__main__":unittest.main()
