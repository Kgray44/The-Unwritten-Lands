"""Native Aspen derivation, private copied source only. Use actual UE RHI.

Retain the identical native tree geometry, skeleton, DynamicWind data,
Nanite settings, source materials/overrides, and exact already qualified
UE source master. Park only now-unreferenced editor packages outside Content.
"""
from pathlib import Path
import hashlib,json,shutil,math,statistics,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root.name=="Wildwood-Lantern-Hollow"
stage=root/"Saved/LanternPrivate"; rp=stage/"receipt.json"
receipt=json.loads(rp.read_text(encoding="utf8"))
intake=json.loads((stage/"aspen-author-input.json").read_text(encoding="utf8"))
source=Path(intake["source"]).resolve();assert source.name=="FoundryTrees"
PREFIX="/Game/Megaplant_Library/Tree_European_Aspen/"
TREE=PREFIX+"Tree_European_Aspen_01/Tree_European_Aspen_01_"
ORIGINAL_MASTER="/ProceduralVegetationEditor/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees"
RUNTIME_MASTER="/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees"
MATERIALS=[PREFIX+"Materials/MI_European_Aspen_"+n for n in ("Bark_01","Foliage_01","Sapling_Foliage")]
lib=u.MaterialEditingLibrary
registry=u.AssetRegistryHelpers.get_asset_registry()
opts=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def relative(pkg):
    assert pkg.startswith("/Game/")
    return "Content/"+pkg.removeprefix("/Game/")+".uasset"
def pkgpath(obj):return obj.get_path_name().split(".")[0]
def deps(pkg):return [str(x) for x in registry.get_dependencies(u.Name(pkg),opts) or []]
auth={r["package"]:r for r in intake["files"]};prior={r["package"]:r for r in receipt["files"]}
assert intake.get("copy_complete") is True and sha(rp)==intake["prior_receipt_sha256"] and not set(prior)&set(auth)
for rel,row in auth.items():
    p=root/rel;original=source/rel
    assert p.resolve().is_relative_to(root/"Content/Megaplant_Library/Tree_European_Aspen") and p.is_file() and not p.is_symlink()
    assert p.stat().st_size==original.stat().st_size==row["source_bytes"] and sha(p)==sha(original)==row["source_sha256"]
for rel,row in prior.items():
    assert sha(root/rel)==row["sha256"] and (root/rel).stat().st_size==row["bytes"],rel
registry.scan_paths_synchronous([PREFIX.rstrip("/"),"/Game/Megaplant_Library/RuntimeMaterials"],True)
master=u.load_asset(RUNTIME_MASTER);assert isinstance(master,u.Material)
assert relative(RUNTIME_MASTER) in prior
def gu(asset,prop):
    try:return list(asset.get_editor_property(prop))
    except Exception:
        if prop=="asset_user_data":raise
        return None
def names(seq):return [v.get_class().get_name() for v in seq if v]
def reflected(obj,exact,alias=None):
    # DynamicWindSkeletalData is an engine UCLASS(MinimalAPI) wrapped by
    # Python as AssetUserData; the native reflected exact C++ property name
    # is authoritative even when no generated Python snake-case alias exists.
    errors=[]
    for name in (exact,alias):
        if name is None:continue
        try:return obj.get_editor_property(name)
        except Exception as exc:errors.append(str(exc))
    raise RuntimeError(f"Unobservable native property {exact}: {errors}")

def signature(asset):
    out={"class":asset.get_class().get_name(),"object":asset.get_path_name()}
    if isinstance(asset,u.SkeletalMesh):
        b=asset.get_bounds()
        out.update(bounds=[b.origin.x,b.origin.y,b.origin.z,b.box_extent.x,b.box_extent.y,b.box_extent.z],
                   height_cm=b.box_extent.z*2,root_z_cm=b.origin.z-b.box_extent.z,
                   skeleton=asset.get_editor_property("skeleton").get_path_name(),
                   materials=[m.material_interface.get_path_name() if m.material_interface else "" for m in asset.get_editor_property("materials")],
                   nanite=str(asset.get_editor_property("nanite_settings")))
        # Actual source-native simulation group readback aids later authored
        # PivotPainter conversion without inventing branch frequencies.
        data=next((x for prop in ("asset_user_data","asset_user_data_editor_only") for x in (gu(asset,prop) or []) if x and x.get_class().get_name()=="DynamicWindSkeletalData"),None)
        assert data is not None,asset.get_path_name()
        assert reflected(data,"bIsEnabled","is_enabled") is True,asset.get_path_name()
        groups=[]
        for group in reflected(data,"SimulationGroups","simulation_groups"):
            values={}
            for name,key in (("bUseDualInfluence","use_dual_influence"),("Influence","influence"),
                    ("MinInfluence","min_influence"),("MaxInfluence","max_influence"),("ShiftTop","shift_top"),
                    ("bIsTrunkGroup","is_trunk_group"),("BaseFrequencyScale","base_frequency_scale"),
                    ("TipFrequencyScale","tip_frequency_scale"),("ModalFrequencyScale","modal_frequency_scale"),
                    ("TipFalloffPower","tip_falloff_power"),("FlutterFrequencyScale","flutter_frequency_scale")):
                values[key]=str(reflected(group,name,key))
            groups.append(values)
        assert groups and all(groups),asset.get_path_name()
        out["dynamic_wind_groups"]=groups
        out["dynamic_wind_object"]=data.get_path_name()
        out["dynamic_wind_enabled"]=True
        protected=[]
        for exact,name in (("SimulationGroupBones","simulation_group_bones"),("BoneChains","bone_chains"),("AuthoredBoneStructure","authored_bone_structure")):
            try:out[name+"_count"]=len(reflected(data,exact,name))
            except RuntimeError as exc:
                if "protected and cannot be read" not in str(exc):raise
                protected.append(exact)
        out["protected_native_fields_deferred"]=protected
    return out

def contact_screen(asset):
    # Native source lower-trunk radial screening, not an assertion that a
    # visual stem matches the canonical physical collision or grapple shaft.
    try:
        bounds=asset.get_bounds();h=2*bounds.box_extent.z;root_z=bounds.origin.z-bounds.box_extent.z
        mesh=u.DynamicMesh()
        u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(asset,mesh,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
        raw=u.GeometryScript_MeshQueries.get_all_vertex_positions(mesh,True)
        arr=next(v for v in (raw if isinstance(raw,tuple) else (raw,)) if isinstance(v,u.GeometryScriptVectorList))
        positions=u.GeometryScript_List.convert_vector_list_to_array(arr)
        bands=[h*x for x in (.02,.04,.06,.10,.15,.20,.30)];bins=[[] for _ in bands]
        width=max(1.,h*.008);stride=max(1,len(positions)//250000)
        for index in range(0,len(positions),stride):
            v=positions[index];z=v.z-root_z
            for i,level in enumerate(bands):
                if abs(z-level)<=width:bins[i].append(math.hypot(v.x,v.y));break
        samples=[]
        for level,values in zip(bands,bins):
            if values:
                values.sort();samples.append({"height_cm":level,"vertices":len(values),"p10_radius_cm":values[int((len(values)-1)*.1)],"median_radius_cm":statistics.median(values)})
        mesh.reset()
        assert samples
        return {"status":"SCREENED","source_vertices":len(positions),"stride":stride,"radial_samples":samples}
    except Exception as e:return {"status":"UNVERIFIED","reason":str(e)}

audits=[];changed=[]
for variant in "ABCD":
    for suffix,typ in (("",u.SkeletalMesh),("_Skeleton",u.Skeleton)):
        pkg=TREE+variant+suffix;rel=relative(pkg);asset=u.load_asset(pkg)
        assert isinstance(asset,typ),(pkg,asset)
        before=signature(asset);contact=contact_screen(asset) if suffix=="" else None;preserved={};removed=0
        for prop in ("asset_user_data","asset_user_data_editor_only"):
            items=gu(asset,prop)
            if items is None:continue
            kept=[v for v in items if not v or v.get_class().get_name()!="ProceduralVegetationLink"]
            removed+=len(items)-len(kept)
            if len(items)!=len(kept):asset.set_editor_property(prop,kept)
            assert names(gu(asset,prop))==names(kept)
            preserved[prop]=names(kept)
        assert removed>0 and signature(asset)==before,(pkg,removed,before)
        if suffix=="":assert any("DynamicWindSkeletalData" in row for row in preserved.values()),pkg
        assert u.EditorAssetLibrary.save_loaded_asset(asset,False)
        runtime_sha=sha(root/rel);assert runtime_sha!=auth[rel]["source_sha256"]
        audits.append({"package":rel,"signature":before,"preserved":preserved,"metadata_removed":removed,"contact_screen":contact,"source_sha256":auth[rel]["source_sha256"],"runtime_sha256":runtime_sha})
        changed.append(rel)
def overrides(mi):
    result={}
    for k in ("scalar_parameter_values","vector_parameter_values","texture_parameter_values","static_parameters","base_property_overrides"):
        try:result[k]=str(mi.get_editor_property(k))
        except Exception:pass
    assert {"scalar_parameter_values","vector_parameter_values","texture_parameter_values"}<=set(result)
    return result
materials=[]
for pkg in MATERIALS:
    mi=u.load_asset(pkg);assert isinstance(mi,u.MaterialInstanceConstant)
    assert pkgpath(mi.get_editor_property("parent"))==ORIGINAL_MASTER,pkg
    props=overrides(mi)
    lib.set_material_instance_parent(mi,master)
    assert pkgpath(mi.get_editor_property("parent"))==RUNTIME_MASTER and overrides(mi)==props,pkg
    assert u.EditorAssetLibrary.save_loaded_asset(mi,False)
    rel=relative(pkg);digest=sha(root/rel);assert digest!=auth[rel]["source_sha256"]
    materials.append({"package":rel,"source_sha256":auth[rel]["source_sha256"],"runtime_sha256":digest,"overrides_preserved":True})
    changed.append(rel)
registry.scan_files_synchronous([str(root/r) for r in changed],True)
# All runtime dependencies recursively admitted, not the editor graph or
# unrelated source variants. Existing receipt roots stay unchanged.
seeds=[TREE+v+s for v in "ABCD" for s in ("","_Skeleton")]+MATERIALS
closure=set();pending=seeds.copy();external=set()
while pending:
    pkg=pending.pop()
    if pkg in closure:continue
    assert pkg.startswith(PREFIX)
    rel=relative(pkg);assert rel in auth,pkg
    closure.add(pkg)
    for dep in deps(pkg):
        assert not dep.startswith("/ProceduralVegetationEditor/") and "/PVE_" not in dep,(pkg,dep)
        if dep.startswith(PREFIX):pending.append(dep)
        elif dep.startswith("/Game/"):
            assert relative(dep) in prior,(pkg,dep)
            external.add(dep)
        else:external.add(dep)
# Do not admit source master if damaged, nor change its already qualified hash.
assert sha(root/relative(RUNTIME_MASTER))==prior[relative(RUNTIME_MASTER)]["sha256"]
assert all(sha(root/r)==row["sha256"] for r,row in prior.items())
for rel,row in auth.items():
    assert sha(source/rel)==row["source_sha256"],rel
runtime={relative(pkg) for pkg in closure}
assert set(changed)<=runtime
# Native material graph was compiled in real RHI during spruce derivation;
# verify the same actual loaded master reports no shader map errors.
errors=list(lib.recompile_material(master));assert not errors,errors
assert sha(root/relative(RUNTIME_MASTER))==prior[relative(RUNTIME_MASTER)]["sha256"],"Existing exact runtime master changed on disk"
rows=[]
for rel in sorted(runtime):
    row=auth[rel];f=root/rel
    rows.append({"package":rel,"bytes":f.stat().st_size,"sha256":sha(f),"source_sha256":row["source_sha256"],"source_bytes":row["source_bytes"],"derived":rel in changed,
                 "derivation":"Aspen preserve native geometry, DynamicWind and source master; strip editor-only links or reparent unchanged MI" if rel in changed else "Exact owner Aspen source dependency"})
park=stage/"AspenAuthoring";assert not park.exists()
excluded=[]
for rel in sorted(set(auth)-runtime):
    src=root/rel;dst=park/rel;assert src.resolve().is_relative_to(root/"Content/Megaplant_Library/Tree_European_Aspen")
    assert sha(src)==auth[rel]["source_sha256"]
    # Loaded UE packages may keep Windows read handles. Do not park while
    # editor owns any source. External exact finalizer runs after clean exit.
    excluded.append(auth[rel])
receipt["files"]+=rows;receipt["bytes"]=sum(r["bytes"] for r in receipt["files"])
receipt["aspen_derivation"]={"source_master":ORIGINAL_MASTER,"runtime_master":RUNTIME_MASTER,"native_meshes":4,"retained_dynamic_wind":4,"reparented_instances":3,
    "source_unchanged":True,"editor_dependencies":[],"runtime_packages":sorted(runtime),"external_dependencies":sorted(external),
    "mesh_audit":audits,"material_audit":materials,"excluded_author_packages":excluded,"shader_errors":len(errors)}
(stage/"aspen-native-audit.json").write_text(json.dumps(receipt["aspen_derivation"],indent=2),encoding="utf8")
tmp=stage/"aspen-native-pending.json";assert not tmp.exists()
tmp.write_text(json.dumps({"prior_receipt_sha256":intake["prior_receipt_sha256"],"receipt":receipt},indent=2),encoding="utf8")
u.log(f"LANTERN_ASPEN_DERIVATION_PREPARED runtime={len(runtime)} excluded={len(excluded)} dynamic_wind=4 reparented=3 editor_refs=0")
