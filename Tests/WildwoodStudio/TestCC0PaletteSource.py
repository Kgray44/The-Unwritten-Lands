"""Static/source contracts only; no Unreal import or runtime claim."""
from pathlib import Path
import ast,json,unittest,sys
ROOT=Path(__file__).resolve().parents[2]
TOOLS=ROOT/"Tools/WildwoodStudio"
sys.path.insert(0,str(TOOLS))
from CC0Source import IDS,EXPECTED_BYTES,EXPECTED_MANIFEST
P=json.loads((TOOLS/"CC0Palette.json").read_text())
CODE=(TOOLS/"RuntimeCC0Import.py").read_text()
class TestSource(unittest.TestCase):
    def test_license_and_provider_hash_manifest(self):
        self.assertEqual(P["license"],"CC0 1.0 Universal")
        self.assertEqual(P["native_status"],"NOT_IMPORTED_NOT_QUALIFIED")
        self.assertEqual(P["acquisition_manifest_sha256"],EXPECTED_MANIFEST)
        self.assertEqual(P["total_bytes"],EXPECTED_BYTES)
        self.assertLess(P["total_bytes"],300_000_000)
        self.assertEqual(tuple(P["files"]),IDS)
        self.assertEqual(sum(v["size"] for a in P["files"].values() for v in a),P["total_bytes"])
        for rows in P["files"].values():
            for x in rows:self.assertTrue(x["url"].startswith("https://dl.polyhaven.org/file/ph-assets/Models/") and len(x["sha256"])==64)
    def test_real_variations_and_rotations(self):
        roles={x["id"]:x["meshes"] for x in P["geometry_rows"]}
        self.assertEqual({k:len(v) for k,v in roles.items()},
            {"nettle_plant":6,"shrub_04":1,"moss_01":12,"dead_tree_trunk_02":1,"root_cluster_01":1,"shrub_02":4})
        self.assertEqual(roles["shrub_04"][0]["admission"],"catalogue_only_grouped")
        self.assertTrue(all(120<m["source_dimensions_cm"][2]<180 for m in roles["shrub_02"]))
        self.assertTrue(all(m["source_authored_rotation_required"] for m in roles["shrub_02"]))
        self.assertTrue(all(m["source_dimensions_cm"][2]<4. for m in roles["moss_01"]))
        self.assertGreater(roles["dead_tree_trunk_02"][0]["source_dimensions_cm"][0],400)
        self.assertGreater(roles["root_cluster_01"][0]["source_dimensions_cm"][0],400)
    def test_private_native_guards_and_pbr(self):
        ast.parse(CODE)
        for token in ["UNWRITTEN_STUDIO_CC0_AUTHOR","StudioCC0Author-","assert not sink.exists()",
                      "assert not (work/\"gaming-mode.gate\").exists()","validate(source)",
                      "flip_green_channel","BLEND_MASKED","MSM_TWO_SIDED_FOLIAGE","MP_OPACITY_MASK",
                      'prop(arm,"R",p.MP_AMBIENT_OCCLUSION)','prop(arm,"G",p.MP_ROUGHNESS)',
                      'prop(arm,"B",p.MP_METALLIC)',"native dimensions disagree","MP_WORLD_POSITION_OFFSET",
                      'LivingGroundRootZ",20','LivingGroundHeight",21',
                      'auto_generate_collision":False','source_authored_rotation_required',
                      "NATIVE_IMPORT_COMPLETE_REQUIRES_FRESH_VISUAL_MOTION_COLLISION_REVIEW"]:
            self.assertIn(token,CODE)
        self.assertNotIn("replace_existing\":True",CODE)
if __name__=="__main__":unittest.main()
