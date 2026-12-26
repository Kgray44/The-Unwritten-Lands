from pathlib import Path
import sys,unittest,random
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from StudioHanamiGroundContinuity import weights,HLSL
from StudioHanamiLitterCoat import weights as coat
from StudioHanamiFarSubstrate import weights as far
class T(unittest.TestCase):
 def test_four_arm_identity(self):
  rng=random.Random(200)
  for _ in range(1200):
   v=[rng.random() for i in range(8)];w=tuple(x/sum(v) for x in v)
   region,grass,litter,canopy,rock,patch,moisture,meadow,forest=[rng.random() for i in range(9)]
   args=(region,grass,litter,canopy,rock,patch,moisture,meadow,forest)
   self.assertEqual(weights(w,*args,0,0),w)
   self.assertEqual(weights(w,*args,1,0),coat(w,*args[:7],1))
   self.assertEqual(weights(w,*args,0,1),far(w,meadow,forest,moisture,patch,1))
   q=weights(w,*args,1,1);self.assertAlmostEqual(sum(q),1.);self.assertEqual(q[4],w[4]);self.assertTrue(all(0<=x<=1 for x in q))
 def test_distinct_map_and_scalar(self):
  w=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
  self.assertIn('ContinuityArm>=0?MapFarUV:Metres,MapPigmentUV,MapLitterUV',w)
  self.assertIn('ContinuityArm>=0?Sec->ProcVertexBuffer[i].UV1:Sec->ProcVertexBuffer[i].UV3',w)
  self.assertIn('coat_uv=3 far_uv=1',w)
  a=(R/'Tools/Verdant/Studio/AuthorHanamiGroundContinuity.py').read_text()
  self.assertIn("len(original_wires)==41",a);self.assertIn("len(w)==43",a)
  self.assertIn("w['StudioMappedLitter'][2]==[3,1.,1.]",a);self.assertIn("coordinate_index',1",a)
  self.assertIn('StudioMappedLitter.x',HLSL);self.assertIn('StudioMappedFarSubstrate.x',HLSL)
if __name__=='__main__':unittest.main()
