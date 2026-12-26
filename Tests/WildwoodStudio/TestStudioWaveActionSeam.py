import ast,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools'))
import StudioInlandWaterWaveActionSeam as S
class Seam(unittest.TestCase):
 def test_actual_source_fragment(self):
  r=ast.parse((ROOT/'Tools/StudioInlandWaterWaveAction.py').read_text())
  old=next(ast.literal_eval(n.value)for n in r.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='NEW'for t in n.targets))
  s=S.patch_fragment(old)
  self.assertIn('studioActionSlope=lerp(studioActionSlope,studioAtlasSlope,spatialConfidence)',s)
  self.assertIn('studioActionResidual=lerp(studioActionResidual,studioAtlasResidual,spatialConfidence)',s)
  self.assertIn('if(waveMeta[0].r>.5)',s)
  self.assertIn('outerConfidence*smoothstep(0.,.5,faceDistance)',s)
  self.assertNotIn('studioActionSlope=0.;studioActionResidual=0.;',s)
  self.assertEqual(s.count('studioAtlasSlope+=dir*'),1)
  self.assertEqual(s.count('studioAtlasResidual+=.5*'),1)
  with self.assertRaises(ValueError):S.patch(old)
 def test_analytic_gate_c1_and_no_boundary_leak(self):
  allc=(True,)*4
  for y in (2.5,5.5,9.):
   self.assertEqual(S.blend_weight((0,y),True,allc),0.)
   self.assertEqual(S.blend_weight((11,y),True,allc),0.)
   self.assertLess(S.blend_weight((1e-5,y),True,allc),1e-8)
   self.assertLess(S.blend_weight((11-1e-5,y),True,allc),1e-8)
  self.assertEqual(S.blend_weight((5.3,5.3),True,allc),1.)
  self.assertEqual(S.blend_weight((5.3,5.3),False,allc),0.)
  east=(True,False,True,True);west=(False,True,True,True)
  self.assertLess(S.blend_weight((5.99999,5.3),True,east),1e-8)
  self.assertEqual(S.blend_weight((6.,5.3),True,west),0.)
  self.assertAlmostEqual(S.blend_weight((5.99999,5.3),True,east),S.blend_weight((6.00001,5.3),True,west),places=8)
  self.assertEqual(S.blend_weight((5.5,5.3),True,east),1.)
  self.assertAlmostEqual(S.blend_weight((5.75,5.3),True,east),.5)
  for i in range(1,100):
   x=i/100.;self.assertGreaterEqual(S.blend_weight((x,5.5),True,allc),S.blend_weight((x-.01,5.5),True,allc))
if __name__=='__main__':unittest.main()
