import math,sys,unittest,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/Verdant/Studio'))
import StudioSteepSlopeV3Material as v
import StudioSteepSlopeV2Material as previous
from StudioGroundMaterial import HLSL as BASELINE,TILE_METRES as AUTHORED
class ContinuousProjection(unittest.TestCase):
    def test_flat_exact_and_steep_area(self):
        for g in (0.,.0775,.1319,.16):
            a,w=v.projection(g,0.,1.)
            self.assertEqual(a,0.)
            self.assertAlmostEqual(sum(w),1.)
        a,w=v.projection(.5913,0.,1.)
        self.assertEqual(a,1.);self.assertGreater(w[0]+w[1],.34);self.assertLess(w[0]+w[1],.43)
        a,w=v.projection(1.57594,0.,1.);self.assertGreater(w[0],.58)
        self.assertEqual(v.TILE_METRES,AUTHORED);self.assertEqual(v.STEEP_TILE_METRES["Rock"],3.25)
    def test_continuity_shared_edge_no_face_direction(self):
        # Two adjacent physical polygons may have distinct normals, while
        # the shared actual vertex normal interpolant is identical at edge.
        face_a=v.normal((.58,.08,1.));face_b=v.normal((.39,.14,1.))
        old_a=previous.projection_weights(*face_a);old_b=previous.projection_weights(*face_b)
        self.assertGreater(math.dist(old_a,old_b),.04)
        shared=v.normal((.5,.11,1.))
        self.assertEqual(v.projection(*shared),v.projection(*shared))
        eps=1e-6
        self.assertLess(math.dist(v.projection(-eps,.58,1.)[1],v.projection(eps,.58,1.)[1]),1e-9)
        self.assertLess(math.dist(v.projection(.5-eps,.11,1.)[1],v.projection(.5+eps,.11,1.)[1]),4e-6)
        self.assertLess(abs(v.projection(.16-eps,0,1)[0]-v.projection(.16+eps,0,1)[0]),1e-8)
        self.assertLess(abs(v.projection(.38-eps,0,1)[0]-v.projection(.38+eps,0,1)[0]),1e-8)
    def test_surface_gradient_normal(self):
        maps=((0.,0.,1.),)*3
        for gn in ((0.,0.,1.),(.59,.10,1.),(-.12,.24,1.)):
            self.assertEqual(v.projected_normal(gn,maps),(0.,0.,1.))
        mapped=((.3,-.1,.9),(.2,.1,.95),(-.15,.2,.92))
        a=v.projected_normal((-1e-6,.6,1.),mapped);b=v.projected_normal((1e-6,.6,1.),mapped)
        self.assertLess(math.dist(a,b),1e-5)
        self.assertAlmostEqual(math.hypot(*a),1.)
    def test_receipt_recovery_requires_fresh_upstream(self):
        from StudioSteepSlopeGraphV3 import author_wires_match
        old={"GeometryNormal":{"node":"MaterialExpressionVertexInterpolator","output":"PS"},"UV0":{"node":"UV","output":""}}
        full={**old,"GeometryNormal":{**old["GeometryNormal"],"upstream_node":"MaterialExpressionVertexNormalWS","upstream_input":"VS","upstream_output":""}}
        self.assertTrue(author_wires_match(full,old))
        self.assertTrue(author_wires_match(full,full))
        self.assertFalse(author_wires_match({**full,"GeometryNormal":{**full["GeometryNormal"],"upstream_node":"Wrong"}},old))
        self.assertFalse(author_wires_match({**full,"UV0":{"node":"Wrong","output":""}},old))
    def test_exact_original_maps_and_sample_grad(self):
        self.assertNotEqual(v.HLSL,previous.HLSL)
        self.assertEqual(v.HLSL.count('.SampleGrad('),33)
        for label in ('Soil','Moss','Leaf','Needle','Rock'):
            for line in BASELINE.splitlines():
                if line.startswith(('float2 '+label+'UV=','float3 '+label+'B=','float3 '+label+'N=','float3 '+label+'P=')):self.assertIn(line,v.HLSL)
        for x in ('cross(ddx(Pm),ddy(Pm))','rawFace','float sx=','float sy=','ddx(MossX)','ddx(RockX)'):
            self.assertNotIn(x,v.HLSL)
        for x in ('float3 axisA=sqrt(gn*gn+.000225)-.015','float3 PX=ddx(Pm), PY=ddy(Pm);','RockB=lerp(RockB,RockProjB,projectionMix);','MossP=lerp(MossP,MossProjP,projectionMix);','SurfaceNormal=normalize'):
            self.assertIn(x,v.HLSL)
        author=(ROOT/'Tools/Verdant/Studio/AuthorStudioSteepSlopeV3.py').read_text()
        graph=(ROOT/'Tools/Verdant/Studio/StudioSteepSlopeGraphV3.py').read_text()
        route=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        native=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp').read_text()
        self.assertIn('connect_material_expressions(geometry_source,"",geometry_interp,"VS")',author)
        self.assertIn('link(geometry_interp,"PS","GeometryNormal")',author)
        self.assertIn('MaterialExpressionVertexInterpolator) and pin=="PS"',graph)
        self.assertIn('MaterialExpressionVertexNormalWS) and out2==[""]',graph)
        self.assertIn('StudioSteepSlopeMaterialV3',route)
        self.assertIn('int(bSteep)+int(bSteepV2)+int(bSteepV3)>1',native)
        self.assertIn('if(bRockShelf&&(bSteep||bSteepV2||bSteepV3))',native)
        self.assertIn('not lib.get_material_property_input_node(master,props.MP_WORLD_POSITION_OFFSET)',author)
if __name__=="__main__":unittest.main()
