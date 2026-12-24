import hashlib
import json
import os
from pathlib import Path
import shutil
import tempfile
import unittest
from unittest.mock import patch
import LanternPrivate as L

class PrivateLanternTests(unittest.TestCase):
    def setUp(self):
        base=Path(r"D:\UnwrittenLands\Evidence\LanternPrivateTests")
        base.mkdir(parents=True,exist_ok=True)
        self.tmp=tempfile.TemporaryDirectory(dir=base)
        self.root=Path(self.tmp.name).resolve();self.assertTrue(self.root.is_relative_to(base.resolve()))
        self.stage=self.root/"private";self.dest=self.root/"Source";self.dest.mkdir()
        rows=[]
        self.extra_hism={f"Content/Foundry/Scans/Test/Test{i}.uasset" for i in range(8)}
        for i,name in enumerate(sorted(self.extra_hism|L.REQUIRED|{"Content/BlackAlder/Test.uasset","Content/MSPresets/Test.uasset","Content/Megaplant_Library/Test.uasset"})):
            path=self.stage.joinpath(*name.split("/"));path.parent.mkdir(parents=True,exist_ok=True);data=f"test-only-{i}".encode();path.write_bytes(data)
            row={"package":name,"bytes":len(data),"sha256":hashlib.sha256(data).hexdigest()}
            if name in L.RUNTIME_SPRUCE:
                row.update(derived=True,derivation="Strip editor-only ProceduralVegetationLink only",source_sha256="0"*64,source_bytes=1)
            if name in L.SPRUCE_INSTANCES or name.startswith(L.MATERIAL_ROOT):
                row.update(derived=True,source_sha256="1"*64,source_bytes=1)
            if name in L.GROUND_REQUIRED:
                digest,size=L.GROUND_REQUIRED[name]
                row.update(derived=True,derivation=L.GROUND_DERIVATION,source_sha256=digest,source_bytes=size)
            rows.append(row)
        self.hism=[{"file":r["package"],"package":"/Game/"+r["package"].removeprefix("Content/").removesuffix(".uasset"),
                    "source_sha256":r.get("source_sha256",r["sha256"]),"runtime_sha256":r["sha256"],"had_usage":True,
                    "instanced_static_meshes":True,"nanite_preserved":True,"parameter_overrides_preserved":True}
                   for r in rows if r["package"] in L.REQUIRED_HISM_MATERIALS|self.extra_hism]
        self.receipt=self.stage/"Saved/LanternPrivate/receipt.json";self.receipt.parent.mkdir(parents=True)
        self.rows=rows;self.write(rows)
        self.env={"UNWRITTEN_LANTERN_PRIVATE":"1","UNWRITTEN_LANTERN_STAGE":str(self.stage)}
    def tearDown(self):self.tmp.cleanup()
    def write(self,rows,**overrides):
        data={"files":rows,"bytes":sum(x["bytes"] for x in rows),
              "runtime_mesh_derivation":{"metadata_removed":"ProceduralVegetationLink","audited_assets":8,"retained_dynamic_wind":4,"authoring_graph_referencers":[],"editor_plugin_referencers":[]},
              "runtime_material_derivation":{"source_master":L.SPRUCE_MASTER_SOURCE,"runtime_master":L.SPRUCE_MASTER_RUNTIME,"copied_assets":1,"reparented_instances":2,"remaining_editor_dependencies":[]},
              "runtime_hism_material_usage":{"required_usage":"InstancedStaticMeshes","audited_assets":len(self.hism),"materials":self.hism},
              "runtime_ground_derivation":{"source_master":L.GROUND_SOURCE_MASTER,"source_instance":L.GROUND_SOURCE_INSTANCE,
                   "runtime_master":L.GROUND_RUNTIME_MASTER,"runtime_instance":L.GROUND_RUNTIME_INSTANCE,
                   "source_code_sha256":L.GROUND_SOURCE_CODE_SHA,"runtime_code_sha256":L.GROUND_RUNTIME_CODE_SHA,"semantic_overrides_preserved":True,
                   "source_packages_unchanged":True,"dependency_packages_checked":3,"missing_dependencies":[],"microrelief_cm":2.8,"parallax_steps":6,"height_channel":"VaORHMap.B","actual_normal":"VaNormalMap","original_custom_wires_preserved":True,"new_input_bindings":{"LanternGroundMix":"MaterialExpressionScalarParameter","LanternReliefCm":"MaterialExpressionScalarParameter","LanternCameraCm":"MaterialExpressionCameraPositionWS"}},
              "excluded_editor_packages":[{"package":L.EDITOR_GRAPH,"sha256":"1"*64,"bytes":1,"reason":"Editor graph; private backup"}]}
        data.update(overrides)
        self.receipt.write_text(json.dumps(data),encoding="utf-8")
    def ticket(self):
        with patch.object(L.shutil,"disk_usage",return_value=shutil._ntuple_diskusage(10**12,0,10**12)):
            return L.requested(self.root,self.env)
    def test_opt_in_copy_hash_cleanup_and_normal_cook(self):
        self.assertIsNone(L.requested(self.root,{}));self.assertEqual(L.cook_args({},self.dest),[])
        t=self.ticket();self.assertEqual(t["files"],len(L.REQUIRED)+len(self.extra_hism)+3);L.install(self.root,self.dest,t);L.ensure(self.root,self.dest,t)
        self.assertTrue(all(L.sha(self.dest/r["package"])==r["sha256"] for r in self.rows));self.assertTrue(L.cook_args({"lantern_private":t},self.dest)[0].startswith("-cookdir="))
        L.cleanup(self.root,self.dest);self.assertTrue(all(not (self.dest/r["package"]).exists() and (self.stage/r["package"]).exists() for r in self.rows))
    def test_existing_identical_package_preserved(self):
        row=self.rows[0];path=self.dest/row["package"];path.parent.mkdir(parents=True);path.write_bytes((self.stage/row["package"]).read_bytes())
        L.install(self.root,self.dest,self.ticket());L.cleanup(self.root,self.dest);self.assertTrue(path.is_file())
    def test_changed_source_or_unexpected_target_refused(self):
        t=self.ticket();p=self.stage/self.rows[0]["package"];old=p.read_bytes();p.write_bytes(b"wrong")
        with self.assertRaises(RuntimeError):L.install(self.root,self.dest,t)
        p.write_bytes(old);unknown=self.dest/"Content/Foundry/unexpected.uasset";unknown.parent.mkdir(parents=True,exist_ok=True);unknown.write_bytes(b"other data")
        with self.assertRaises(RuntimeError):L.install(self.root,self.dest,t)
        self.assertEqual(unknown.read_bytes(),b"other data")
    def test_changed_receipt_and_traversal_rejected(self):
        t=self.ticket();self.receipt.write_text(self.receipt.read_text()+"\n")
        with self.assertRaises(RuntimeError):L.install(self.root,self.dest,t)
        for name in ("Content/Foundry/../../outside.uasset","Content/Other/asset.uasset","C:/secret.uasset","Content/Foundry/secret.png"):
            with self.assertRaises(ValueError):L.entry_name(name)
        self.write(self.rows[:-1])
        # Force required omission irrespective of row order.
        self.write([r for r in self.rows if r["package"] not in L.REQUIRED])
        with self.assertRaises(ValueError):L.manifest(self.receipt)
    def test_unqualified_runtime_derivation_rejected(self):
        raw=json.loads(self.receipt.read_text())
        for overrides in (
            {"runtime_mesh_derivation":None},
            {"runtime_mesh_derivation":{**raw["runtime_mesh_derivation"],"retained_dynamic_wind":3}},
            {"runtime_mesh_derivation":{**raw["runtime_mesh_derivation"],"authoring_graph_referencers":["/Game/Unexpected"]}},
            {"runtime_mesh_derivation":{**raw["runtime_mesh_derivation"],"editor_plugin_referencers":["/ProceduralVegetationEditor/Samples"]}},
            {"excluded_editor_packages":[]},
            {"runtime_material_derivation":None},
            {"runtime_hism_material_usage":None},
            {"runtime_hism_material_usage":{**raw["runtime_hism_material_usage"],"audited_assets":16}},
            {"runtime_hism_material_usage":{**raw["runtime_hism_material_usage"],"materials":[{**v,"instanced_static_meshes":False} if i==0 else v for i,v in enumerate(self.hism)]}},
            {"runtime_material_derivation":{**raw["runtime_material_derivation"],"remaining_editor_dependencies":["/ProceduralVegetationEditor/Sample"]}},
            {"runtime_material_derivation":{**raw["runtime_material_derivation"],"copied_assets":99}},
        ):
            self.write(self.rows,**overrides)
            with self.assertRaises(ValueError):L.manifest(self.receipt)
        self.write(self.rows+[{"package":L.EDITOR_GRAPH,"bytes":1,"sha256":"1"*64}])
        with self.assertRaises(ValueError):L.manifest(self.receipt)
        self.write([{**r,"derived":False} if r["package"] in L.RUNTIME_SPRUCE else r for r in self.rows])
        with self.assertRaises(ValueError):L.manifest(self.receipt)
    def test_ground_native_derivation_rejects_missing_or_wrong_source(self):
        raw=json.loads(self.receipt.read_text());ground=raw["runtime_ground_derivation"]
        for wrong in (None,{**ground,"source_packages_unchanged":False},{**ground,"semantic_overrides_preserved":False},
                      {**ground,"runtime_code_sha256":ground["source_code_sha256"]},{**ground,"runtime_code_sha256":"bad"},{**ground,"runtime_code_sha256":"4"*64},
                      {**ground,"source_code_sha256":"3"*64},{**ground,"microrelief_cm":0},{**ground,"parallax_steps":12},{**ground,"height_channel":"invented"},{**ground,"actual_normal":None},{**ground,"original_custom_wires_preserved":False},{**ground,"new_input_bindings":{}},
                      {**ground,"runtime_master":"/Game/Foundry/Unexpected"},{**ground,"dependency_packages_checked":0},
                      {**ground,"missing_dependencies":["/Game/Unexpected"]}):
            self.write(self.rows,runtime_ground_derivation=wrong)
            with self.assertRaises(ValueError):L.manifest(self.receipt)
        for wrong in ({"source_sha256":"0"*64},{"source_bytes":0},{"derived":False},{"derivation":"arbitrary"}):
            self.write([{**r,**wrong} if r["package"] in L.GROUND_REQUIRED else r for r in self.rows])
            with self.assertRaises(ValueError):L.manifest(self.receipt)
        self.write(self.rows+[{"package":L.GROUND_RUNTIME_ROOT+"Unexpected.uasset","bytes":1,"sha256":"7"*64}])
        with self.assertRaises(ValueError):L.manifest(self.receipt)
    def test_v3_ecology_exact_ground_policy(self):
        raw=json.loads(self.receipt.read_text());ground=raw["runtime_ground_derivation"]
        with patch.object(L.shutil,"disk_usage",return_value=shutil._ntuple_diskusage(10**12,0,10**12)):
            with self.assertRaises(RuntimeError):L.requested(self.root,{**self.env,"UNWRITTEN_LANTERN_ECOLOGY":"1"})
        v3={**ground,"runtime_code_sha256":L.GROUND_VIBRANT_CODE_SHA,"new_input_bindings":L.GROUND_V3_BINDINGS,
            "ecology_policy":L.GROUND_ECOLOGY_POLICY,"ecology_default":1.,"prior_runtime_code_sha256":L.GROUND_RUNTIME_CODE_SHA,
            "minimum_scan_share":.42,"actual_source_channels":["color","normal","roughness","occlusion"]}
        self.write(self.rows,runtime_ground_derivation=v3)
        with patch.object(L.shutil,"disk_usage",return_value=shutil._ntuple_diskusage(10**12,0,10**12)):
            self.assertTrue(L.requested(self.root,{**self.env,"UNWRITTEN_LANTERN_ECOLOGY":"1"})["ground_ecology_derived"])
        for wrong in ({"ecology_default":0.},{"new_input_bindings":L.GROUND_V2_BINDINGS},
                      {"prior_runtime_code_sha256":"1"*64},{"minimum_scan_share":0.},
                      {"actual_source_channels":["color"]},{"runtime_code_sha256":L.GROUND_RUNTIME_CODE_SHA}):
            self.write(self.rows,runtime_ground_derivation={**v3,**wrong})
            with self.assertRaises(ValueError):L.manifest(self.receipt)

    def test_exact_opaque_grass_receipt(self):
        source=next(r for r in self.rows if r["package"]=="Content/"+L.GRASS_SOURCE.removeprefix("/Game/")+".uasset")
        runtime={"package":L.GRASS_OPAQUE_FILE,"bytes":1,"sha256":"f"*64,"derived":True,"source_sha256":source["sha256"],"source_bytes":source["bytes"],"derivation":L.GRASS_DERIVATION}
        native_texture={"package":"Content/"+L.GRASS_NATIVE_TEXTURE.removeprefix("/Game/")+".uasset","bytes":1,"sha256":L.GRASS_NATIVE_TEXTURE_SHA}
        grass={"source_package":L.GRASS_SOURCE,"derived_package":L.GRASS_OPAQUE,"source_sha256":source["sha256"],"runtime_sha256":runtime["sha256"],
               "gltf_sha256":L.GRASS_GLTF_SHA,"base_color_sha256":L.GRASS_COLOR_SHA,"mesh_primitives":17,"vertex_attributes":["NORMAL","POSITION","TEXCOORD_0"],
               "alpha_mode":"BLEND","source_alpha":1.,"base_color_jpeg_components":3,"metallic_factor":0,"double_sided":True,"new_blend_mode":"OPAQUE",
               "native_texture":L.GRASS_NATIVE_TEXTURE,"native_texture_sha256":L.GRASS_NATIVE_TEXTURE_SHA,
               "native_alpha_export_format":"PNG_RGBA8","native_alpha_export_sha256":L.GRASS_NATIVE_ALPHA_PNG_SHA,"native_alpha_audit_sha256":L.GRASS_NATIVE_AUDIT_SHA,
               "native_alpha":{"width":2048,"height":2048,"pixels":4194304,"minimum":255,"maximum":255,"explicit_alpha_bits":8},
               "native_export_transparent_control":{"width":4096,"height":4096,"pixels":16777216,"minimum":0,"maximum":255,"explicit_alpha_bits":8},
               "native_source_blend":"TRANSLUCENT","native_derived_blend":"OPAQUE","serialized_reopen_verified":True,"native_pre_save_blend_override":True,"native_post_save_blend_override":True,"native_fresh_process_blend_override":True,"parameter_overrides_preserved":True,"two_sided_preserved":True,"shading_model_preserved":True,
               "instanced_static_meshes":True,"nanite_usage_preserved":True,"source_package_unchanged":True,"dependency_packages_checked":7,"missing_dependencies":[]}
        with patch.object(L.shutil,"disk_usage",return_value=shutil._ntuple_diskusage(10**12,0,10**12)):
            with self.assertRaises(RuntimeError):L.requested(self.root,{**self.env,"UNWRITTEN_LANTERN_GRASS_OPAQUE":"1"})
        self.write(self.rows+[runtime,native_texture],runtime_grass_opaque=grass)
        self.assertTrue(self.ticket()["grass_opaque_derived"])
        for change in ({"source_alpha":.5},{"native_derived_blend":"TRANSLUCENT"},{"vertex_attributes":["COLOR_0"]},
                       {"parameter_overrides_preserved":False},{"source_sha256":"5"*64},{"base_color_jpeg_components":4},{"native_alpha_export_format":"TGA_RGB24"},{"native_alpha":None},{"native_export_transparent_control":None},{"native_alpha_export_sha256":"0"*64},{"serialized_reopen_verified":False},{"native_pre_save_blend_override":False},{"native_post_save_blend_override":False},{"native_fresh_process_blend_override":False}):
            self.write(self.rows+[runtime,native_texture],runtime_grass_opaque={**grass,**change})
            with self.assertRaises(ValueError):L.manifest(self.receipt)
        self.write(self.rows+[runtime])
        with self.assertRaises(ValueError):L.manifest(self.receipt)

    def test_modified_canonical_copy_preserved(self):
        L.install(self.root,self.dest,self.ticket());p=self.dest/self.rows[0]["package"];p.write_bytes(b"changed")
        with self.assertRaises(RuntimeError):L.cleanup(self.root,self.dest)
        self.assertEqual(p.read_bytes(),b"changed")

class BoundedSourceReceipt(unittest.TestCase):
    def test_exact_optional_bounded_source_proof(self):
        from LanternPrivate import bounded_alder_wind,ALDER_WIND_SHADER_SHA,ALDER_BOUNDED_SHADER_SHA,ALDER_WIND_ROOT
        self.assertFalse(bounded_alder_wind(None))
        self.assertFalse(bounded_alder_wind({"shader_sha256":ALDER_WIND_SHADER_SHA}))
        ticket={"shader_sha256":ALDER_BOUNDED_SHADER_SHA,"bounded_source_v2":{"previous_shader_sha256":ALDER_WIND_SHADER_SHA,
            "prior_receipt_sha256":"1"*64,"only_changed_runtime_packages":[ALDER_WIND_ROOT+x+".uasset" for x in ("MF_SimpleWind","MA_Foliage")],
            "exact_topology_unchanged":True,"native_compile_errors":[],"original_author_and_masks_preserved":True}}
        self.assertTrue(bounded_alder_wind(ticket))
        for key,val in (("exact_topology_unchanged",False),("native_compile_errors",["err"]),("only_changed_runtime_packages",[])):
            bad=dict(ticket, bounded_source_v2=dict(ticket["bounded_source_v2"],**{key:val}))
            with self.assertRaises(ValueError):bounded_alder_wind(bad)
    def test_fresh_juvenile_flutter_receipt(self):
        from LanternPrivate import bounded_alder_wind,ALDER_WIND_SHADER_SHA,ALDER_BOUNDED_SHADER_SHA,ALDER_FLUTTER_SHADER_SHA,ALDER_WIND_ROOT
        base=dict(prior_receipt_sha256="1"*64,only_changed_runtime_packages=[ALDER_WIND_ROOT+x+".uasset" for x in ("MF_SimpleWind","MA_Foliage")],exact_topology_unchanged=True,native_compile_errors=[],original_author_and_masks_preserved=True)
        ticket={"shader_sha256":ALDER_FLUTTER_SHADER_SHA,"bounded_source_v2":dict(base,previous_shader_sha256=ALDER_WIND_SHADER_SHA),
                "young_flutter_v3":dict(base,previous_shader_sha256=ALDER_BOUNDED_SHADER_SHA,fresh_saved_node_verified=True,fresh_saved_shader_sha256=ALDER_FLUTTER_SHADER_SHA)}
        self.assertTrue(bounded_alder_wind(ticket))
        for key,val in (("fresh_saved_node_verified",False),("fresh_saved_shader_sha256",ALDER_BOUNDED_SHADER_SHA),("previous_shader_sha256",ALDER_WIND_SHADER_SHA),("only_changed_runtime_packages",[])):
            with self.assertRaises(ValueError):
                bounded_alder_wind(dict(ticket,young_flutter_v3=dict(ticket["young_flutter_v3"],**{key:val})))
        with self.assertRaises(ValueError):
            bounded_alder_wind(dict(ticket,shader_sha256=ALDER_BOUNDED_SHADER_SHA))
if __name__=="__main__":unittest.main()
