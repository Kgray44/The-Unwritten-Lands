import hashlib, math, os, sys, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/Verdant/Studio'))
from StudioSteepSlopeMaterial import HLSL, projection_weights, PROJECTED, DETAIL_METRES
from StudioGroundMaterial import HLSL as V1
class Steep(unittest.TestCase):
    def test_actual_original(self):
        private=os.environ.get("STUDIO_STEEP_SLOPE_ORIGINAL")
        if not private:self.skipTest("actual private binary unavailable")
        b=Path(private).read_bytes()
        self.assertEqual(hashlib.sha256(b).hexdigest(),"40455effb010e78e06333a930ef17688b9bd613b076da3e22de72f766f469930")
        marker=b"// Studio custom procedural mesh: source PBR"
        self.assertEqual(b.count(marker),1);i=b.index(marker)
        self.assertEqual(b[i:b.index(b"\x00",i)].decode(),V1)
    def test_weights(self):
        self.assertEqual(projection_weights(0,0,1),(0,0,1))
        for grade in (0,.1,.25,.5913,.9,1,2,10,100):
            for azi in range(0,360,5):
                w=projection_weights(grade*math.cos(math.radians(azi)),grade*math.sin(math.radians(azi)),1)
                self.assertAlmostEqual(sum(w),1.)
                self.assertTrue(all(0<=x<=1 for x in w))
        self.assertEqual(projection_weights(.2,0,1),(0,0,1))
        self.assertGreater(projection_weights(10,0,1)[0],.99)
        self.assertAlmostEqual(projection_weights(1,1,1)[0],projection_weights(-1,1,1)[0])
    def test_material_abi(self):
        self.assertEqual(PROJECTED,("Moss","Rock"))
        self.assertEqual(HLSL.count("SampleGrad("),33)
        for line in V1.splitlines():
            self.assertIn(line,HLSL)
        self.assertIn("float3 Pm=float3(UV0*2.,WorldCm.z*.01)",HLSL)
        self.assertIn("normalize(cross(gn,tx))",HLSL)
        self.assertIn("clamp(RockDG,-1.,1.)*.24",HLSL)
        self.assertNotIn("PixelDepthOffset",HLSL)
        self.assertTrue(all(.8<=x<=1.2 for x in DETAIL_METRES.values()))
    def test_private_gate(self):
        body=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp').read_text()
        self.assertIn("bSteep?SteepSlope:bWetTrial?WetFilm:bTrial?Trial:Reference",body)
        self.assertIn('WayfinderTest-Studio-Coverage-SteepSlope-',body)
        self.assertRegex(body,r'if\(\(bSteep\|\|bSteepV2\|\|bSteepV3\|\|bSlopeWitness\|\|bRockShelf\|\|bShelfSite\)&&\(!bTrial\|\|bEcology\|\|LocalPreviewRequested\(\)')
        route=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        self.assertIn('TEXT("StudioSteepSlopeMaterial")',route)
        for name in ('Author','Verify'):
            code=(ROOT/f'Tools/Verdant/Studio/{name}StudioSteepSlope.py').read_text()
            self.assertIn('root.name=="WildwoodStudioSteepSlopeAuthor"',code)
            self.assertIn('MP_WORLD_POSITION_OFFSET',code)
            self.assertIn('MI_WildwoodStudioGroundSteepSlope',code)
    def test_native_proven_wiring(self):
        tool=ROOT/'Tools/Verdant/Studio'
        a=(tool/'AuthorStudioSteepSlope.py').read_text()
        b=(tool/'VerifyStudioSteepSlope.py').read_text()
        g=(tool/'StudioSteepSlopeGraph.py').read_text()
        self.assertIn('initial=list(custom.get_editor_property("inputs"))',a)
        self.assertIn('custom.set_editor_property("inputs",[])',a)
        self.assertIn('assert lib.add_custom_input(custom,name)>=0',a)
        self.assertIn('assert wires==r["native_wires"]',b)
        self.assertIn('==25',g)
        self.assertIn('u.MaterialExpressionVertexNormalWS',g)
        self.assertIn('u.MaterialExpressionWorldPosition',g)
if __name__=="__main__":unittest.main()
