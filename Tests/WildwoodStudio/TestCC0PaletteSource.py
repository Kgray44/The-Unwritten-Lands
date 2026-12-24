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
        for token in ["UNWRITTEN_STUDIO_CC0_AUTHOR","StudioCC0Author-","Unsealed existing namespace",
                      "assert not (work/\"gaming-mode.gate\").exists()","validate(source)",
                      "flip_green_channel","BLEND_MASKED","MSM_TWO_SIDED_FOLIAGE","MP_OPACITY_MASK",
                      'prop(arm,"R",p.MP_AMBIENT_OCCLUSION)','prop(arm,"G",p.MP_ROUGHNESS)',
                      'prop(arm,"B",p.MP_METALLIC)',"native dimensions disagree","MP_WORLD_POSITION_OFFSET",
                      'LivingGroundRootZ",20','LivingGroundHeight",21',
                      'auto_generate_collision":False','"transform_vertex_to_absolute":True',
                      "NATIVE_IMPORT_COMPLETE_REQUIRES_FRESH_VISUAL_MOTION_COLLISION_REVIEW"]:
            self.assertIn(token,CODE)
        self.assertNotIn("replace_existing\":True",CODE)
    def test_fresh_native_package_seal(self):
        verify=(TOOLS/"VerifyPrivateCC0.py").read_text()
        ast.parse(verify)
        for token in ["FRESH_NATIVE_ASSET_GRAPH_AND_PACKAGE_SEAL_PASS_RUNTIME_UNQUALIFIED",
                      "native_lod0_triangles", "fresh_simple_collision_count", "fresh_convex_collision_count",
                      "get_material_property_input_node_output_name","flip_green_channel",
                      "get_inputs_for_material_expression","primitive_data_index","MPC_SHA",
                      "include_hard_package_references=True","unsealed private dependency",
                      "seal();assert sha(mpc_file)",'runtime_motion_contact_opacity_rendered":"NOT_RUN"',
                      'new_runtime_registered":False']:
            self.assertIn(token,verify)
        self.assertNotIn("save_loaded_asset",verify)
        self.assertNotIn("import_asset_tasks",verify)
    def test_native_import_fails_closed_before_runtime(self):
        for token in ["UNWRITTEN_STUDIO_CC0_YIELD","native_simple_collision_count","native_convex_collision_count",
                      'a.get_num_triangles(0)==spec["triangles"]','"build_nanite":False',
                      "FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS"]:
            self.assertIn(token,CODE)
        self.assertNotIn("add_instances",CODE)
    def test_actual_fbx_author_transforms_and_variants(self):
        native=json.loads((TOOLS/"CC0FBXNativePalette.json").read_text())
        self.assertEqual(native["source_manifest_sha256"],EXPECTED_MANIFEST)
        self.assertEqual(native["source_fbx_model_count"],31)
        self.assertEqual(native["source_candidate_lod0_count"],28)
        rows={r["id"]:r for r in native["rows"]}
        self.assertEqual({k:len(v["meshes"]) for k,v in rows.items()},{
            "nettle_plant":6,"shrub_04":4,"moss_01":12,"dead_tree_trunk_02":4,"root_cluster_01":1,"shrub_02":4})
        self.assertTrue(all(r["source_unit_scale_cm"]==1 for r in rows.values()))
        self.assertTrue(all(all(abs(s-100)<.001 for s in m["source_model_scale"]) for r in rows.values() for m in r["meshes"]))
        self.assertEqual(sum(m["triangles"] for m in rows["shrub_04"]["meshes"]),27327)
        self.assertEqual(sorted(m["triangles"] for m in rows["dead_tree_trunk_02"]["meshes"]),[10390,20782,41564,83128])
        self.assertEqual(sum(m["admission"]=="catalogue_only_alternate_lod" for m in rows["dead_tree_trunk_02"]["meshes"]),3)
        self.assertEqual(sum(m["admission"]=="native_qualification_pending" for r in rows.values() for m in r["meshes"]),28)
    def test_native_single_mesh_identity_and_fresh_reuse(self):
        self.assertIn('len(row["meshes"])==len(meshes)==1',CODE)
        self.assertIn('expected=folder+"/StaticMeshes/"+aid+"_2k."+aid+"_2k"',CODE)
        self.assertIn('a.get_path_name()==expected',CODE)
        self.assertIn('a.get_num_triangles(0)==spec["triangles"]',CODE)
        self.assertIn('native dimensions disagree with actual source',CODE)
        self.assertIn('sha(reuse_path)==os.environ.get("UNWRITTEN_STUDIO_CC0_REUSE_SHA")',CODE)
        self.assertIn('verify_material_graph(u,lib,mpc,w,existing_material',CODE)
        self.assertIn('assert not prior and len(receipt["rows"])==26',CODE)
        self.assertIn('fresh_native_graph_geometry_readback":True',CODE)
        self.assertIn('if resume and aid in resume["roles"]:continue',CODE)
    def test_source_dimensions_not_async_platform(self):
        from TextureSourceHeader import registry_dimensions
        self.assertEqual(registry_dimensions({"Dimensions":"2048x2048"}),[2048,2048])
        for value in ("32x32","1024x1024","2048x1024","",None):
            with self.assertRaises(ValueError):registry_dimensions({"Dimensions":value})
        verify=(TOOLS/"VerifyPrivateCC0.py").read_text()
        self.assertIn("get_tag_values(tex.get_path_name())",verify)
        self.assertIn("provider_texture(source_root,asset_id,name)",verify)
        self.assertIn("actual_filename==source_file",verify)
        self.assertIn("dimensions==source_dimensions==[2048,2048]",verify)
        self.assertIn("platform_size_before",verify)
        self.assertIn("platform_size_after",verify)
        self.assertIn('"runtime_full_resolution_residency":"NOT_MEASURED"',verify)
        self.assertNotIn("(tex.blueprint_get_size_x(),tex.blueprint_get_size_y())==(2048,2048)",verify)
    def test_author_helpers_not_shadowed_in_resume_scope(self):
        import ast
        main=next(n for n in ast.parse(CODE).body if isinstance(n,ast.FunctionDef) and n.name=="main")
        targets=[]
        def visit(node):
            if isinstance(node,(ast.FunctionDef,ast.Lambda,ast.AsyncFunctionDef,ast.ClassDef)):return
            if isinstance(node,ast.Name) and isinstance(node.ctx,ast.Store):targets.append(node.id)
            for c in ast.iter_child_nodes(node):visit(c)
        helpers={n.name for n in main.body if isinstance(n,ast.FunctionDef)}
        for node in main.body:visit(node)
        self.assertFalse(helpers.intersection(targets),helpers.intersection(targets))
        self.assertIn("m=create_material(folder",CODE)
        self.assertIn("existing_material=u.load_asset",CODE)
    def test_exact_fbx_shrub_size_and_builtin_dependency(self):
        native=json.loads((TOOLS/"CC0FBXNativePalette.json").read_text())
        shrubs=next(x["meshes"] for x in native["rows"] if x["id"]=="shrub_02")
        self.assertEqual(len(shrubs),4)
        for q in shrubs:
            self.assertEqual(q["source_dimensions_cm"],q["source_fbx_authored_dimensions_cm"])
            self.assertTrue(99.<q["source_dimensions_cm"][2]<138.)
            self.assertTrue(all(abs(r-.8125837)<1e-5 for r in q["fbx_to_gltf_dimension_ratio"]))
        verify=(TOOLS/"VerifyPrivateCC0.py").read_text()
        self.assertIn('INTERCHANGE_PIPELINE="/Interchange/Pipelines/DefaultTexturePipeline"',verify)
        self.assertIn('elif dep==INTERCHANGE_PIPELINE:',verify)
        self.assertIn('sha(pipeline)==INTERCHANGE_PIPELINE_SHA and sha(descriptor)==INTERCHANGE_DESCRIPTOR_SHA',verify)
        self.assertIn('engine_dependency_seal',verify)
        self.assertNotIn('dep.startswith("/Interchange/")',verify)
if __name__=="__main__":unittest.main()
