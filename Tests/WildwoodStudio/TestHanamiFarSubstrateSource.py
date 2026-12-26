from pathlib import Path
import sys,unittest,random
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from StudioHanamiFarSubstrate import habitat,weights,HLSL,BLOCK
class T(unittest.TestCase):
 def test_physical_roles(self):
  self.assertEqual(habitat(.8,.12,.72,.1,.1,.98,.10,wet=True),(0.,0.))
  self.assertEqual(habitat(.8,.12,.72,.1,.1,.98,.10,d=1.8),(0.,0.))
  self.assertEqual(habitat(.8,.12,.72,.78,.1,.98,.10),(0.,0.))
  self.assertEqual(habitat(.8,.12,.72,.1,.1,.75,.65),(0.,0.))
  self.assertGreater(habitat(.85,.12,.72,.1,.2,.98,.10)[0],.95)
  self.assertGreater(habitat(.05,.86,.72,.1,.85,.98,.10)[1],.95)
  self.assertEqual(habitat(.05,.86,.72,.1,.85,.98,.10)[0],0.)
 def test_weight_conservation_and_identity(self):
  g=random.Random(919)
  for _ in range(1200):
   w=[g.random() for i in range(8)];w=[v/sum(w) for v in w]; m,f,p,q=[g.random() for i in range(4)]
   self.assertEqual(weights(w,m,f,p,q,0),tuple(w))
   self.assertEqual(weights(w,0,0,p,q,1),tuple(w))
   a=weights(w,m,f,p,q,1);self.assertAlmostEqual(sum(a),1.);self.assertEqual(a[4],w[4]);self.assertTrue(all(0<=x<=1 for x in a))
  a=weights((.8,.03,.03,.03,.08,.01,.01,.01),1,0,.6,.6,1);self.assertGreater(a[7],.85)
 def test_source_gates(self):
  w=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
  self.assertIn('V.NZ<.85f||V.Rock>.66f',w);self.assertIn('WetZero<=0||MeadowPositive<=0||ForestPositive<=0',w);self.assertIn('camera_independent=1 authored_habitat=1 physical_roots_claim=0',w)
  self.assertIn('float FarRemain=1.-FarMeadow-FarForest;',HLSL);self.assertIn('float2 MeadowUV=UV0*1.428571429;',HLSL)
  self.assertNotIn('CameraPosition',HLSL);self.assertNotIn('RockW*=',BLOCK)
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  self.assertIn('far_substrate_scope',s);self.assertIn('far_substrate_geometry_scope',s)
if __name__=='__main__':unittest.main()
