"""Optional private bounded static source seedling derivative, after Aspen/V3.

Run only in isolated D: source project with explicit native author admission.
Prior receipt and every installed stage package are checked and preserved.
"""
from pathlib import Path
import hashlib,json,sys,shutil,time,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root.name=="Wildwood-Lantern-Hollow"
sys.path.insert(0,str(root/"Tools/Verdant/Lantern"))
from AlderMotionV2 import V1,V2,V1_SHA,V2_SHA
stage=root/"Saved/LanternPrivate";rp=stage/"receipt.json";receipt=json.loads(rp.read_text(encoding="utf8"))
wind=receipt["runtime_alder_wind"]
assert wind["shader_sha256"]==V1_SHA and wind["native_compile_errors"]==[] and wind["source_unchanged"]
files={r["package"]:r for r in receipt["files"]}
func="/Game/BlackAlder/RuntimeWind/MF_SimpleWind";master="/Game/BlackAlder/RuntimeWind/MA_Foliage"
def rel(pkg):return "Content/"+pkg.removeprefix("/Game/")+".uasset"
def digest(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
for k,row in files.items():
    p=root/k;assert p.resolve().is_relative_to(root/"Content") and p.is_file() and not p.is_symlink() and digest(p)==row["sha256"] and p.stat().st_size==row["bytes"],k
previous_sha=digest(rp)
backup=stage/f"AlderWindBeforeBounded-{time.time_ns()}"
for p in (rp,root/rel(func),root/rel(master)):
    out=backup/p.relative_to(root);out.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,out);assert digest(out)==digest(p)
lib=u.MaterialEditingLibrary
f=u.load_asset(func);m=u.load_asset(master);assert isinstance(f,u.MaterialFunction) and isinstance(m,u.Material)
def topology(obj):
    material=isinstance(obj,u.Material)
    nodes=list(lib.get_material_expressions(obj) if material else lib.get_material_function_expressions(obj))
    names={n.get_name():i for i,n in enumerate(nodes)}
    rows=[]
    for n in nodes:
        inputs=list(lib.get_material_expression_input_names(n));linked=list(lib.get_inputs_for_material_expression(obj,n) if material else lib.get_inputs_for_material_function_expression(obj,n))
        outputs=list(lib.get_input_node_output_names_for_material_expression(n));assert len(inputs)==len(linked)==len(outputs)
        rows.append((n.get_name(),n.get_class().get_name(),[(str(k),names[v.get_name()] if v else None,str(o)) for k,v,o in zip(inputs,linked,outputs)]))
    return rows
before_function,before_master=topology(f),topology(m)
nodes=list(lib.get_material_function_expressions(f))
candidates=[n for n in nodes if isinstance(n,u.MaterialExpressionCustom) and n.get_editor_property("code").strip()==V1]
assert len(candidates)==1,"Exact V1 source custom node must be present"
node=candidates[0];node.set_editor_property("code",V2)
assert node.get_editor_property("code").strip()==V2 and topology(f)==before_function
lib.update_material_function(f);assert topology(f)==before_function and topology(m)==before_master
assert u.EditorAssetLibrary.save_loaded_asset(f,False)
errors=list(lib.recompile_material(m));assert not errors,errors
assert topology(m)==before_master and topology(f)==before_function
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
changed={rel(func),rel(master)}
for k,row in files.items():
    p=root/k
    if k in changed:
        row["sha256"]=digest(p);row["bytes"]=p.stat().st_size
    else:assert digest(p)==row["sha256"] and p.stat().st_size==row["bytes"],k
for row in wind["assets"]:
    p=rel(row["runtime"])
    if p in changed:row["sha256"]=files[p]["sha256"]
    else:assert row["sha256"]==files[p]["sha256"]
registry=u.AssetRegistryHelpers.get_asset_registry();registry.scan_files_synchronous([str(root/k) for k in changed],True)
options=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
for pkg in (func,master):
    assert not any(str(d).startswith("/ProceduralVegetationEditor/") for d in registry.get_dependencies(u.Name(pkg),options) or [])
wind["shader_sha256"]=V2_SHA
wind["bounded_source_v2"]={"previous_shader_sha256":V1_SHA,"prior_receipt_sha256":previous_sha,"only_changed_runtime_packages":sorted(changed),"exact_topology_unchanged":True,"native_compile_errors":errors,"original_author_and_masks_preserved":True}
receipt["bytes"]=sum(row["bytes"] for row in receipt["files"])
assert digest(rp)==previous_sha
tmp=rp.with_suffix(".bounded-pending");tmp.write_text(json.dumps(receipt,indent=2),encoding="utf8");tmp.replace(rp)
u.log(f"LANTERN_ALDER_BOUNDED_V2 actual_compile_errors={len(errors)} exact_topology=1 changed_runtime_packages=2")
