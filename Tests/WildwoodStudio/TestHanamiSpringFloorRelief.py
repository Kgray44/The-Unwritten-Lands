import unittest,sys,math
from pathlib import Path
T=Path(__file__).resolve().parents[2]/'Tools/Verdant/Studio';sys.path.insert(0,str(T))
class Relief(unittest.TestCase):
 def test_owner_and_unchanged_roles(self):
  import StudioHanamiSpringFloorMaterial as old,StudioHanamiSpringFloorRelief as new
  self.assertEqual(new.HLSL.replace(new.RELIEF_BLOCK,'').replace('SpringDx,SpringDy','ddx(SpringCoverUV),ddy(SpringCoverUV)'),old.HLSL)
  self.assertEqual(new.SOURCE_METRES,2.10)
  self.assertNotIn('WorldPositionOffset',new.RELIEF_BLOCK);self.assertNotIn('PixelDepthOffset',new.RELIEF_BLOCK)
  self.assertIn('SpringCoverORH.SampleGrad',new.RELIEF_BLOCK)
 def test_parallax_sign_depth_and_flat_return(self):
  import StudioHanamiSpringFloorRelief as n
  uv=(.21,.84);v=(.6,0.,.8)
  self.assertEqual(n.offset(uv,v,0.,1.,.0005,lambda u,v:.5),uv)
  self.assertEqual(n.offset(uv,(0.,0.,1.),.012,1.,.0005,lambda u,v:.5),uv)
  a=n.offset(uv,v,.012,1.,.0005,lambda u,v:.5);b=n.offset(uv,(-.6,0.,.8),.012,1.,.0005,lambda u,v:.5)
  self.assertLess(a[0],uv[0]);self.assertGreater(b[0],uv[0]);self.assertAlmostEqual(uv[0]-a[0],b[0]-uv[0],places=10)
  self.assertLessEqual(math.dist(uv,a)*n.SOURCE_METRES,n.MAX_DEPTH_M*.75+1e-10)
  self.assertEqual(n.offset(uv,(1.,0.,.01),.012,1.,.0005,lambda u,v:.5),uv)
  self.assertEqual(n.offset(uv,v,.012,1.,.01,lambda u,v:.5),uv)
  self.assertEqual(n.offset(uv,v,.012,0.,.0005,lambda u,v:.5),uv)
  self.assertEqual(n.offset(uv,v,.012,1.,.0005,lambda u,v:1.),uv)
 def test_declared_geometry_not_mutated(self):
  s=(T/'AuthorHanamiSpringFloorRelief.py').read_text(encoding='utf8')
  for x in ('duplicate_asset','MP_WORLD_POSITION_OFFSET','MP_PIXEL_DEPTH_OFFSET','old_packages','original_wires','fresh','StudioSpringReliefM'):self.assertIn(x,s)
if __name__=='__main__':unittest.main()
