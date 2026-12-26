from pathlib import Path
import unittest,random,sys
ROOT=Path(__file__).resolve().parents[2]; W=ROOT/'Source/UnwrittenLands/WildwoodStudio'; TOOLS=ROOT/'Tools/Verdant/Studio';sys.path.insert(0,str(TOOLS))
from StudioHanamiLitterCoat import weights,amount,HLSL,BASE
class Tests(unittest.TestCase):
 def test_weights_conservation_and_control(self):
  r=random.Random(931)
  for i in range(1200):
   raw=[r.random()for _ in range(8)];w=tuple(v/sum(raw)for v in raw);a=[r.random()for _ in range(7)]
   q=weights(w,*a,1.);self.assertAlmostEqual(sum(q),1.);self.assertTrue(all(0<=v<=1 for v in q));self.assertEqual(tuple(q[j]for j in (3,4,5,7)),tuple(w[j]for j in (3,4,5,7)));self.assertEqual(weights(w,*a,0.),w)
 def test_role_strength_and_dry_gate(self):
  w=(.45,.10,.08,.03,.07,.06,.15,.06);q=weights(w,.95,.35,.85,.7,.12,.65,.65,1.)
  self.assertGreater(q[1]+q[2]-(w[1]+w[2]),.40);self.assertEqual(weights(w,0.,.0,.8,.7,.12,.65,.65,1.),w);self.assertEqual(weights(w,.95,.95,.8,.7,.12,.65,.65,1.),w);self.assertEqual(weights(w,.95,.35,0.,0.,.12,.65,.65,1.),w);self.assertLess(amount(.95,.35,.35,.18,.6,.4,1.),.08)
 def test_unaltered_pbr_render_path(self):
  self.assertEqual(HLSL.count('return saturate(base*wetDiffuse);'),1)
  for line in ('float3 base=','float3 normal=','float rough=','float ao=','float wetDiffuse=','SurfaceRough='):
   self.assertEqual(next(x for x in BASE.splitlines()if x.startswith(line)),next(x for x in HLSL.splitlines()if x.startswith(line)))
 def test_exact_map_readback_and_scope(self):
  w=(W/'StudioWorld.cpp').read_text(encoding='utf-8-sig'); n=(W/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf-8-sig'); a=(TOOLS/'AuthorHanamiLitterCoat.py').read_text(encoding='utf-8-sig')
  for x in ('Site.Biome.Litter','Site.CanopyPotential','UV3.Equals(MapLitterUV[i]','wet_zero','actual_scalar','same_pbr=1 geometry_unchanged=1 optical_cover=0'):self.assertIn(x,w)
  self.assertIn('Requested!=Transformation',n);self.assertIn('CoatValue=bFixtureProfile',n);self.assertIn('len(w)==41',a);self.assertIn("SRC+'.M_HanamiMeadowSurface'",a);self.assertIn("DST+'.M_HanamiLitterCoat'",a);self.assertIn('w.pop(\'StudioMappedLitter\')[2]==[3,1.,1.]',a)
if __name__=='__main__':unittest.main()
