import ast,hashlib,json,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];TOOLS=ROOT/"Tools/Verdant/Studio";sys.path.insert(0,str(TOOLS))
from StudioGroundMaterial import HLSL as BASE,PARAMS as BASE_PARAMS,TILE_METRES as BASE_TILES
from StudioTileableRockMaterial import HLSL,PARAMS,TILE_METRES
class Test(unittest.TestCase):
    def test_only_rock_projection_scale_and_real_source(self):
        self.assertEqual(HLSL.replace("float2 RockUV=UV0*0.666666667;","float2 RockUV=UV0*0.363636364;"),BASE)
        self.assertEqual(PARAMS,BASE_PARAMS)
        self.assertEqual({**TILE_METRES,"Rock":5.5},BASE_TILES)
        self.assertEqual(TILE_METRES["Rock"],3.)
        plan=json.loads((TOOLS/"StudioTileableRockSource.json").read_bytes())
        self.assertEqual((plan["asset"],plan["license"],plan["resolution"],plan["scale_m"]),("mossy_rock","CC0",2048,3.))
        self.assertEqual(set(plan["bindings"]),{"RockBase","RockNormal","RockORH"})
        for row in plan["bindings"].values():self.assertEqual(len(row["source"]["sha256"]),64)
    def test_strict_native_author_and_fresh(self):
        for name in ("AuthorStudioTileableRock.py","VerifyStudioTileableRock.py","StudioTileableRockInputs.py"):ast.parse((TOOLS/name).read_text())
        author=(TOOLS/"AuthorStudioTileableRock.py").read_text();fresh=(TOOLS/"VerifyStudioTileableRock.py").read_text()
        self.assertIn("replace_existing=False",author);self.assertIn("flip_green_channel",author);self.assertIn("verify_wires",author);self.assertIn("wire_receipt==r",fresh)
        self.assertIn("MP_WORLD_POSITION_OFFSET",fresh);self.assertIn("MP_PIXEL_DEPTH_OFFSET",fresh)
    def test_height_provenance_preserves_original_author_and_actual_new_orh(self):
        inputs=(TOOLS/"StudioTileableRockInputs.py").read_text();fresh=(TOOLS/"VerifyStudioTileableRock.py").read_text();author=(TOOLS/"AuthorStudioTileableRock.py").read_text()
        self.assertIn('channels["mismatch_pixels"]=={"R":0,"G":0,"B":0}',inputs)
        self.assertIn('effective_rock_sources(inputs,plan,bindings)',author)
        self.assertIn('842129d3ee9fbdd9b9f10b7972dba645aea14bf29c1197550855c0066ad7e97f',fresh)
        self.assertIn('actual["RockORH"].get_path_name()==FOLDER+"/T_MossyRockORH.T_MossyRockORH"',fresh)
        self.assertIn('"source_height_provenance":effective',fresh)
    def test_runtime_scope_unchanged_default(self):
        src=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp").read_text();hud=(ROOT/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text();w=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioGroundTextureWitness.h").read_text()
        self.assertIn("!bTileableWitness||!bTrial",src);self.assertIn("bTileable?TileableRock:bSlopeLayerDiagnostic",src);self.assertIn("bTileable?TileableRockBase:RockBase",src)
        self.assertIn("WayfinderTest-Studio-Coverage-SteepSlope-TileableRock-",src);self.assertIn("actual tileable rock final close camera refused",hud)
        self.assertIn("&&!bTileableRock",w)
        ordinary=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioRoute.h").read_text()
        reviewed=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioReviewedPreviewNative.cpp").read_text()
        bermuda=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioBermudaTrialNative.cpp").read_text()
        for flag in ("StudioTileableRockTrial","StudioTileableRockWitness","StudioGustStreamlineWitness"):
            token='TEXT("'+flag+'")'
            self.assertIn(token,ordinary)
            self.assertIn(token,bermuda)
            self.assertNotIn(token,reviewed)

if __name__=="__main__":unittest.main()
