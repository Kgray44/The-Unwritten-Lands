"""Portable mapping invariants and exact untouched PBR contract; not native render."""
import ast,math,sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
import StudioTileableRockProjectionMaterial as P
from StudioTileableRockMaterial import HLSL as BASE,PARAMS as BASE_PARAMS,TILE_METRES as BASE_TILES

class Projection(unittest.TestCase):
 def test_signed_seam_continuity_and_normal_rotation(self):
  sampler=lambda uv:(math.sin(2*math.pi*uv[0])+math.cos(2*math.pi*uv[1]))*.5
  for x,y,axis in ((-2.,.37,0),(.37,-2.,1),(-.24,.24,0),(.49,.51,0)):
   for plane in range(3):
    before=[x,y];after=[x,y];before[axis]-=1.e-7;after[axis]+=1.e-7
    self.assertLess(abs(P.sample_plane(tuple(before),plane,sampler)-P.sample_plane(tuple(after),plane,sampler)),2.e-5)
  for rotation in range(4):
   v=(.2,-.7);self.assertEqual(P.inverse_rotate(P.rotate(v,rotation),rotation),v)
 def test_partition_and_flat_steep_projection(self):
  for x,y in ((-2.71,3.25),(2.1,-.94),(.25,.75),(0.,0.)):
   vertices=P.lattice((x,y));self.assertEqual(len(vertices),3)
   self.assertAlmostEqual(sum(w for _,w in vertices),1.)
   self.assertTrue(all(w>=0 for _,w in vertices))
  self.assertEqual(P.axis_weights((0,0,1)),(0.,0.,1.))
  self.assertGreater(P.axis_weights((.999,0,.04))[0],.9)
  for n in ((.5,-.3,.8),(-.5,.3,.8),(0,0,1)):
   self.assertAlmostEqual(sum(P.axis_weights(n)),1.)
 def test_exact_nonrock_and_pbr_contract(self):
  self.assertEqual(P.PARAMS,BASE_PARAMS);self.assertEqual(P.TILE_METRES,BASE_TILES)
  self.assertEqual(P.ROCK_TILE_METRES,3.)
  self.assertEqual(P.HLSL.replace(P.PROJECTION_BLOCK,P.BASELINE_ROCK_BLOCK),BASE)
  self.assertEqual(P.PROJECTION_BLOCK.count('RockBase.SampleGrad('),9)
  self.assertEqual(P.PROJECTION_BLOCK.count('RockNormal.SampleGrad('),9)
  self.assertEqual(P.PROJECTION_BLOCK.count('RockORH.SampleGrad('),9)
  self.assertIn('GeometryNormal',P.PROJECTION_BLOCK);self.assertIn('WorldCm',P.PROJECTION_BLOCK)
  self.assertEqual(P.PROJECTION_BLOCK.count('ddx('),1)
  self.assertEqual(P.PROJECTION_BLOCK.count('ddy('),1)
  self.assertIn('ddx(RockUV3)',P.PROJECTION_BLOCK)
  self.assertNotIn('PixelDepthOffset',P.HLSL)
 def test_native_author_fresh_are_additive_and_scoped(self):
  d=R/'Tools/Verdant/Studio'
  a=(d/'AuthorStudioTileableRockProjection.py').read_text(encoding='utf8')
  f=(d/'VerifyStudioTileableRockProjection.py').read_text(encoding='utf8')
  guard=(d/'StudioTileableRockProjectionInputs.py').read_text(encoding='utf8')
  for src in (a,f,guard):ast.parse(src)
  self.assertIn('root==STAGE',a);self.assertIn('root==STAGE',f)
  self.assertIn('UNWRITTEN_STUDIO_ROCK_PROJECTION_AUTHOR',a)
  self.assertIn('UNWRITTEN_STUDIO_ROCK_PROJECTION_FRESH',f)
  self.assertIn('verify_inputs(root)==before',f)
  self.assertNotIn('import_asset_tasks',a);self.assertNotIn('save_loaded_asset',f)
  for token in ('M_WildwoodStudioGroundTileableRockProjection','MI_WildwoodStudioGroundTileableRockProjection','VertexInterpolator','MP_WORLD_POSITION_OFFSET','MP_PIXEL_DEPTH_OFFSET'):
   self.assertIn(token,a)
  self.assertIn('fresh["source_height_provenance"]',guard)
  self.assertIn('exact(DONOR/row["package"],row)',guard)
  self.assertIn('len(author["files"])==5',guard)
  self.assertIn('wire_receipt=verify_wires',a);self.assertIn('wires==r["native_wires"]',f)
  self.assertIn('len(r["files"])==2',f)
 def test_stochastic_breaks_exact_periodic_repeat(self):
  f=lambda uv:.5+.5*math.sin(2*math.pi*uv[0])*.6+.2*math.cos(2*math.pi*uv[1])
  points=[(i/17,j/19) for i in range(-19,20) for j in range(-16,17)]
  plain=sum(abs(f(p)-f((p[0]+1,p[1]))) for p in points)/len(points)
  decor=sum(abs(P.sample_plane(p,2,f)-P.sample_plane((p[0]+1,p[1]),2,f)) for p in points)/len(points)
  self.assertLess(plain,1.e-12);self.assertGreater(decor,.025)
if __name__=='__main__':unittest.main()
