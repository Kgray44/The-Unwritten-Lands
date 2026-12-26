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
        # Synthetic packages exercise the same immutable source validation,
        # without including any private licensed binary in the fixture.
        authored={r["package"]:(r["sha256"],r["bytes"],L.TWIG_REQUIRED[r["package"]][2]) for r in rows if r["package"] in L.TWIG_REQUIRED}
        source_patch=patch.dict(L.TWIG_REQUIRED,authored);source_patch.start();self.addCleanup(source_patch.stop)
        self.twig=[{"file":name,"sha256":h,"bounds_cm":bounds,"material":"/Game/"+L.TWIG_BARK.removeprefix("Content/").removesuffix(".uasset")} for name,(h,size,bounds) in authored.items()]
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
              "runtime_twig_sources":{"source_meshes_unchanged":True,"assets":self.twig,"dependency_packages_checked":12,"missing_dependencies":[],"remaining_editor_dependencies":[]},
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
    def test_twig_source_rejects_missing_wrong_bounds_hash_material(self):
        for changed in (self.twig[:-1],[{**self.twig[0],"bounds_cm":[0,0,0]},*self.twig[1:]],
                        [{**self.twig[0],"sha256":"0"*64},*self.twig[1:]],
                        [{**self.twig[0],"material":"/Game/Wrong"},*self.twig[1:]]):
            self.write(self.rows,runtime_twig_sources={"source_meshes_unchanged":True,"assets":changed,"dependency_packages_checked":12,"missing_dependencies":[],"remaining_editor_dependencies":[]})
            with self.assertRaises(ValueError):L.manifest(self.receipt)
        for wrong in ({"dependency_packages_checked":0},{"missing_dependencies":["/Game/Missing"]},{"remaining_editor_dependencies":["/ProceduralVegetationEditor/Asset"]}):
            witness={"source_meshes_unchanged":True,"assets":self.twig,"dependency_packages_checked":12,"missing_dependencies":[],"remaining_editor_dependencies":[]}
            self.write(self.rows,runtime_twig_sources={**witness,**wrong})
            with self.assertRaises(ValueError):L.manifest(self.receipt)
        self.write(self.rows,runtime_twig_sources={"source_meshes_unchanged":False,"assets":self.twig,"dependency_packages_checked":12,"missing_dependencies":[],"remaining_editor_dependencies":[]})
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
    def test_modified_canonical_copy_preserved(self):
        L.install(self.root,self.dest,self.ticket());p=self.dest/self.rows[0]["package"];p.write_bytes(b"changed")
        with self.assertRaises(RuntimeError):L.cleanup(self.root,self.dest)
        self.assertEqual(p.read_bytes(),b"changed")

if __name__=="__main__":unittest.main()
