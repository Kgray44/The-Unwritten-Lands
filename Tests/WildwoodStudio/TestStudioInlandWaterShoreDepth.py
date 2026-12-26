import sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools'))
import StudioInlandWaterShoreDepth as S
class ShoreDepth(unittest.TestCase):
 def test_continuous_saturated_depth_and_energy(self):
  for w in (.064,.078,.155,.29,.46,.68,.802):
   self.assertEqual(S.gain(0.,w),0.)
   self.assertEqual(S.gain(.11,w),1.)
   self.assertEqual(S.gain(8.,w),1.)
   a=[S.gain(i*.001,w)for i in range(111)]
   self.assertTrue(all(0<=x<=1 for x in a))
   self.assertTrue(all(x<=y+1e-12 for x,y in zip(a,a[1:])))
   self.assertLess(1.-S.gain(.11-1e-5,w),1e-8)
   self.assertLess(S.gain(.005,w)**2,.6)
  self.assertGreater(S.gain(.015,.078),S.gain(.015,.68))
 def test_source_abi_and_no_new_foam_or_flow(self):
  h=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHydraulicWitness.h').read_text()
  self.assertIn('Query.DepthM/.11',h)
  self.assertIn('studioShoreDepthM=.11*saturate(water)',S.NEW)
  self.assertIn('studioAmp*=studioDepthEnvelope',S.NEW)
  self.assertNotIn('foam',S.NEW.lower())
  self.assertNotIn('riverjet',S.NEW.lower())
  with self.assertRaises(ValueError):S.patch('wrong')
if __name__=='__main__':unittest.main()
