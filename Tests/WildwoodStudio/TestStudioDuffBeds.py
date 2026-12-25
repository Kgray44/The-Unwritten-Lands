import sys,unittest,math
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools/Verdant/Studio"))
import StudioDuffBedsMaterial as d
import StudioGroundMaterial as v
class Duff(unittest.TestCase):
 def test_habitat_interruption(self):
    vals=[d.mask(x*.25,y*.25,.575585,.494065,.180801,.418036) for x in range(320,384) for y in range(-448,-384)]
    self.assertGreater(sum(x>.5 for x in vals)/len(vals),.10)
    self.assertGreater(sum(x<.1 for x in vals)/len(vals),.10)
    self.assertEqual(d.mask(88,-100,.1,.05,.8,.9),0.)
    self.assertEqual(d.mask(88,-100,.6,.6,.8,.2),0.)
    self.assertLess(abs(d.mask(-16-1e-6,4,.6,.6,.1,.2)-d.mask(-16+1e-6,4,.6,.6,.1,.2)),1e-4)
 def test_rock_and_pbr_unchanged(self):
    w=v.coverage(.575585,.494065,.180801,.418036)
    for x in range(80,96):
      q=d.transfer(w,x,-100,.575585,.494065,.180801,.418036)
      self.assertAlmostEqual(sum(q),1);self.assertEqual(q[4],w[4]);self.assertTrue(all(z>=0 for z in q))
    self.assertEqual(d.TILE_METRES,v.TILE_METRES)
    for term in ("SurfaceNormal=normalize","SurfaceAO=saturate(ao)","return saturate(base*wetDiffuse)","float2 metres=UV0*2."):
      self.assertIn(term,d.HLSL)
 def test_native_scope(self):
    s=ROOT/"Source/UnwrittenLands/WildwoodStudio"
    n=(s/"StudioGroundLifeNative.h").read_text();h=(s/"StudioGroundLife.h").read_text();w=(s/"StudioWorld.cpp").read_text()
    for term in ("DuffTileCap=144","DuffClusterCap=12","DuffBeds::Coverage","form->ReliefM","prior.Id==id","WaterDepthM"):
      self.assertIn(term,h)
    for term in ("GroundContactLitter","StudioDuffBedsGeometry","Surface.LineTraceComponent(Footprint","NoCollision","SetCanEverAffectNavigation(false)","STUDIO_DUFF_INSTANCE","STUDIO_DUFF_TILE","SetCastShadow(IsDuff)"):
      self.assertIn(term,n)
    self.assertLess(w.index("DuffPhysical.push_back"),w.index("std::erase_if(Plan.Items"))
    self.assertIn("PhysicalConflict(Loose,Art)",w)
    self.assertIn("LocalPreviewRequested()",(s/"StudioDuffBedsScope.h").read_text())
if __name__=="__main__":unittest.main()
