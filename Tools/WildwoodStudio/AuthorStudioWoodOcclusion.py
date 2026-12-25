"""Private woody-only conventional DF candidate, never full opaque foliage.
Use native source-model bark triangles only, no Nanite leaf instances, no
synthetic hulls. This changes no original source asset. Actual fresh DF and
spatial transport qualification are independent.
"""
import hashlib,json,os,re
from pathlib import Path
import unreal as u
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert ROOT.parent.parent==Path(r"D:\UnwrittenLands") and ROOT.name=="Project" and re.fullmatch(r"WildwoodStudioWoodOcclusionAuthor-[a-f0-9]{8,40}",ROOT.parent.name)
assert os.environ.get("UNWRITTEN_STUDIO_WOOD_AUTHOR")=="1"
RECEIPT=ROOT/"Saved/StudioWoodSource.json"
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
manifest=json.loads(RECEIPT.read_text())
assert manifest["status"]=="PRIVATE_EXACT_TREE_SOURCE_COPY" and manifest["publication_authority"] is False
for row in manifest["private_files"]:
    p=(ROOT/row["package"]).resolve()
    assert p.is_relative_to(ROOT/"Content") and p.is_file() and p.stat().st_size==row["bytes"] and sha(p)==row["sha256"]
# Independent native package dependency closure; no missing game assets.
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
options=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
allowed={"/Game/"+row["package"].removeprefix("Content/").removesuffix(".uasset") for row in manifest["private_files"]}
def dependency_closure(source):
    pending=[source.split(".")[0]];seen=set()
    while pending:
        package=pending.pop()
        if package in seen:continue
        seen.add(package)
        if package.startswith("/Game/"):
            assert package in allowed, f"Unsealed native source dependency: {package}"
            assert u.EditorAssetLibrary.does_asset_exist(package),f"Missing native source dependency: {package}"
            pending.extend(str(x) for x in registry.get_dependencies(package,options) or [])
        elif not package.startswith(("/Script/","/Engine/")):
            assert u.EditorAssetLibrary.does_asset_exist(package),f"Unresolved installed dependency: {package}"
    return sorted(seen)
folder="/Game/Foundry/StudioWoodOcclusion"
outdir=ROOT/"Content/Foundry/StudioWoodOcclusion"
assert not outdir.exists() or (outdir.is_dir() and not any(outdir.iterdir()))
u.EditorAssetLibrary.make_directory(folder)
from collections import Counter
def histogram(dm):
    _,ids,has=u.GeometryScript_Materials.get_all_triangle_material_i_ds(dm)
    assert has
    return dict(Counter(u.GeometryScript_List.convert_index_list_to_array(ids)))
def copy_root(asset):
    dm=u.DynamicMesh()
    lod=u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL,lod_index=0)
    _,outcome=u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(asset,dm,u.GeometryScriptCopyMeshFromAssetOptions(),lod)
    assert outcome==u.GeometryScriptOutcomePins.SUCCESS and dm.get_triangle_count()>0
    return dm
out=[];materials={}
for species in ("Norway_Spruce","European_Aspen"):
    for letter in "ABC":
        name=f"Tree_{species}_01_{letter}";base=f"/Game/Megaplant_Library/Tree_{species}"
        source=f"{base}/Tree_{species}_01/{name}.{name}"
        bark=f"{base}/Materials/MI_{species}_Bark_01.MI_{species}_Bark_01"
        dependencies=dependency_closure(source)
        asset=u.load_asset(source);assert isinstance(asset,u.SkeletalMesh) and asset.get_path_name()==source
        mat=[r.material_interface for r in asset.get_editor_property("materials")]
        # Exact bark role slot0; fail if source variant differs rather than
        # reclassify foliage/decoration triangles as wood.
        assert mat[0].get_path_name()==bark and sum(m.get_path_name()==bark for m in mat)==1
        dm=copy_root(asset);original=histogram(dm)
        assert set(original)<=set(range(len(mat))) and original.get(0,0)>1000
        for material_id,n in sorted(original.items()):
            if material_id:
                _,removed=u.GeometryScript_Materials.delete_triangles_by_material_id(dm,material_id)
                assert removed==n
        # UE's GetAllTriangleMaterialIDs includes -1 for deleted sparse
        # triangle-ID slots, not real triangles. Verify exact invalid-slot
        # count and real count, compact IDs natively, then re-prove histogram.
        sparse=histogram(dm);excluded=sum(v for k,v in original.items() if k!=0)
        assert sparse.get(0)==original[0] and sparse.get(-1,0)==excluded and set(sparse)<={0,-1} and dm.get_triangle_count()==original[0]
        u.GeometryScript_MeshRepair.compact_mesh(dm)
        assert histogram(dm)=={0:original[0]} and dm.get_triangle_count()==original[0]
        u.log(f"STUDIO_WOOD_COMPACT source={source} excluded={excluded} sparse_holes={sparse.get(-1,0)} actual_kept={dm.get_triangle_count()}")
        old=mat[0]
        if bark not in materials:
            lib=u.MaterialEditingLibrary;usage=u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
            if not lib.has_material_usage(old,usage):
                dup=u.EditorAssetLibrary.duplicate_asset(bark,folder+"/MI_Wood_"+old.get_name())
                assert isinstance(dup,u.MaterialInstanceConstant)
                lib.set_material_usage_override(dup,usage,True,True);lib.update_material_instance(dup)
                assert lib.has_material_usage(dup,usage) and u.EditorAssetLibrary.save_loaded_asset(dup,False)
                materials[bark]=dup
            else:materials[bark]=old
        path=folder+"/SM_Wood_"+name
        assert not u.EditorAssetLibrary.does_asset_exist(path)
        opt=u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_collision=False,enable_nanite=False)
        sm,outcome=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,path,opt)
        assert isinstance(sm,u.StaticMesh) and outcome==u.GeometryScriptOutcomePins.SUCCESS
        chosen=materials[bark]
        opts=u.GeometryScriptCopyMeshToAssetOptions(replace_materials=True,new_materials=[chosen],new_material_slot_names=[asset.get_editor_property("materials")[0].material_slot_name],enable_remove_degenerates=False)
        _,outcome=u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm,sm,opts,u.GeometryScriptMeshWriteLOD(lod_index=0),False)
        assert outcome==u.GeometryScriptOutcomePins.SUCCESS
        sm.set_editor_property("generate_mesh_distance_field",True)
        # StaticMeshEditorSubsystem is unavailable in a commandlet. Use
        # dedicated native source-model readback; do not guess defaults or
        # override an unsupported source configuration.
        assert sm.get_editor_property("generate_mesh_distance_field")
        assert u.StudioWoodReadback.verify_wood_source_build_settings(sm)
        assert not sm.get_editor_property("nanite_settings").get_editor_property("enabled")
        assert [x.material_interface.get_path_name() for x in sm.get_editor_property("static_materials")]==[chosen.get_path_name()]
        assert u.EditorAssetLibrary.save_loaded_asset(sm,False)
        out.append({"source":source,"native_source_dependencies":dependencies,"asset":sm.get_path_name(),"source_material_ids":original,"wood_triangles":original[0],"excluded_triangles":sum(original.values())-original[0],"source_bark":bark,"actual_material":chosen.get_path_name(),"assembly_parts_included":False,"nanite":False,"distance_field_requested":True})
        u.log(f"STUDIO_WOOD_AUTHOR source={source} kept={original[0]} excluded={sum(original.values())-original[0]}")
assert len(out)==6
for row in manifest["private_files"]:
    p=ROOT/row["package"];assert p.stat().st_size==row["bytes"] and sha(p)==row["sha256"]
files=[{"package":p.relative_to(ROOT).as_posix(),"sha256":sha(p),"bytes":p.stat().st_size} for p in sorted((ROOT/"Content/Foundry/StudioWoodOcclusion").glob("*.uasset"))]
(ROOT/"Saved/StudioWoodAuthor.json").write_text(json.dumps({"status":"WOOD_ONLY_AUTHOR_PASS_FRESH_DF_UNVERIFIED","source_receipt_sha256":sha(RECEIPT),"rows":out,"private_files":files,"publication_authority":False},indent=2))
u.log("STUDIO_WOOD_AUTHOR COMPLETE meshes=6")
