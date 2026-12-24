import json,math,random,re,sys,unittest
from pathlib import Path
TOOL=Path(__file__).resolve().parents[3]/"Tools/Verdant/Studio"
sys.path.insert(0,str(TOOL))
from StudioGroundMaterial import LAYERS,TILE_METRES,HLSL,coverage,height_weights,wetting

class StudioGroundTest(unittest.TestCase):
    def test_normalized_bounded_weights(self):
        rng=random.Random(204)
        for _ in range(3000):
            fields=[rng.uniform(-.2,1.2) for _ in range(4)]
            w=coverage(*fields);h=[rng.random() for _ in range(5)]
            q=height_weights(w,h)
            self.assertTrue(all(math.isfinite(x) and x>=0 for x in q))
            self.assertAlmostEqual(sum(w),1.)
            self.assertAlmostEqual(sum(q),1.)
            self.assertTrue(all(x!=0 or y==0 for x,y in zip(w,q)))
    def test_semantic_endpoints_no_black(self):
        self.assertEqual(coverage(.9,.9,.9,.9,0),(1.,0.,0.,0.,0.))
        self.assertGreater(coverage(.9,.9,0.,.1)[1],.5)  # damp canopy moss
        self.assertGreater(coverage(.1,.1,1.,1.)[-1],.99) # exposed real rock
        w=coverage(.3,.8,0.,.1)
        self.assertGreater(w[2]+w[3],.45) # canopy litter
        self.assertEqual(height_weights((0,0,0,0,1),(1,1,1,1,0)),(0,0,0,0,1))
    def test_height_only_changes_existing_coverage(self):
        w=(.5,.5,0,0,0)
        self.assertEqual(height_weights(w,(.5,)*5),w)
        q=height_weights(w,(0,1,1,1,1));self.assertGreater(q[1],q[0])
        self.assertEqual(q[2:],(0.,0.,0.))
        self.assertEqual(height_weights(w,(0,1,1,1,1),0),w)
    def test_wetting_conserves_dry_and_bounded_rock_response(self):
        self.assertEqual(wetting(0,0,0),(1.,0.))
        self.assertGreater(wetting(1,0,1)[0],wetting(1,0,0)[0])
        self.assertGreaterEqual(wetting(1,0,0)[0],.78)
        self.assertLessEqual(wetting(1,0,0)[1],.16)
        self.assertEqual(wetting(1,0,0,0),(1.,0.))
    def test_source_pbr_no_stock_tint_or_fake_geometry(self):
        self.assertEqual(TILE_METRES["Soil"],2.)
        self.assertEqual(set(TILE_METRES),set(LAYERS))
        self.assertEqual(HLSL.count(".SampleGrad("),15)
        self.assertEqual(set(re.findall(r"SampleGrad\((\w+Sampler)",HLSL)),{"SoilBaseSampler","SoilNormalSampler","SoilORHSampler"})
        self.assertEqual(HLSL.count("UnpackNormalMap("),5)
        self.assertNotIn("GroundTint",HLSL)
        self.assertNotIn("WorldPositionOffset",HLSL)
        self.assertIn("SurfaceAO=saturate(ao)",HLSL)
        self.assertIn("SurfaceNormal=normalize",HLSL)
    def test_exact_manifest_five_layers_real_height(self):
        p=json.loads((TOOL/"StudioGroundSources.json").read_text())
        self.assertEqual(set(p["texture_bindings"]),{n+m for n in LAYERS for m in ("Base","Normal","ORH")})
        self.assertEqual(set(p["height_provenance"]),set(LAYERS))
        self.assertEqual(len(p["files"]),20)
        self.assertTrue(all(len(x["sha256"])==64 and x["package"].endswith(".uasset") and x["bytes"]>0 for x in p["files"]))
        self.assertTrue("4K_H" in p["height_provenance"]["Soil"] and "4K_H" in p["height_provenance"]["Rock"])

if __name__=="__main__":unittest.main()
