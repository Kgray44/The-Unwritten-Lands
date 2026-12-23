"""Author only a private Alder material derivative after exact native audit.
The old reference materials, mesh assets and source D stage stay unchanged.
Requires reviewed local graph-plan JSON, no automatic guessing or mutation.
"""
from pathlib import Path
import hashlib,json,re,sys,unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root.name=="Wildwood-Lantern-Hollow"
sys.path.insert(0,str(root/"Tools/Verdant/Lantern"))
from AlderMotion import SHADER,SHADER_INPUTS,validate_graph_plan
from GraphWirePlan import normalized,plan_rewires
stage=root/"Saved/LanternPrivate"
audit=json.loads((stage/"native-alder-wind.json").read_text())
plan=json.loads((root/"Tools/Verdant/Lantern/AlderWindPlan.json").read_text())
assert validate_graph_plan(audit,plan)
# The actual source has no PivotPainter mesh hierarchy. Do not silently
# derive a SimpleWind branch if an admitted instance selects Advanced Wind.
near_materials={p:info for p,info in audit["materials"].items() if "/Materials/SimpleWind/" in p}
distant_materials={p:info for p,info in audit["materials"].items() if "/Materials/Impostor/" in p}
assert len(near_materials)==6 and len(distant_materials)==6
for material,info in near_materials.items():
    switches=info.get("switches",{})
    assert "audit_error" not in switches,(material,switches)
    assert str(switches.get("Advanced Wind","")).lower()=="false",(material,switches)

rp=stage/"receipt.json";receipt=json.loads(rp.read_text());files={r["package"]:r for r in receipt["files"]}
lib=u.MaterialEditingLibrary;assets=u.EditorAssetLibrary
source_function="/Game/MSPresets/MS_Foliage_Material/MaterialFunctions/Foliage/MF_SimpleWind"
source_master="/Game/MSPresets/MS_Foliage_Material/MasterMaterials/MA_Foliage"
runtime_root="/Game/BlackAlder/RuntimeWind"
def path(o):return o.get_path_name().split(".")[0]
def file(p):return root/"Content"/(p.removeprefix("/Game/")+".uasset")
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def rel(p):return file(p).relative_to(root).as_posix()
def runtime(p):return runtime_root+"/"+p.rsplit("/",1)[1]
assert sha(file(source_function))==plan["simple_sha256"]
expected={r["package"]:r["runtime_sha256"] for r in audit["graphs"]}
assert sha(file(source_master))==expected[source_master]
def duplicate(p):
    old=u.load_asset(p);assert old
    assert not assets.does_asset_exist(runtime(p)),("Private derivatives already exist; preserve and review before retry",runtime(p))
    new=assets.duplicate_asset(p,runtime(p));assert new and old!=new and old.get_class()==new.get_class()
    return old,new
def expressions(obj):
    return list(lib.get_material_expressions(obj) if isinstance(obj,u.Material) else lib.get_material_function_expressions(obj))
def topo(obj):
    ns=expressions(obj);index={n.get_name():i for i,n in enumerate(ns)}
    result=[]
    for n in ns:
        names=list(lib.get_material_expression_input_names(n));sources=list(lib.get_inputs_for_material_expression(obj,n) if isinstance(obj,u.Material) else lib.get_inputs_for_material_function_expression(obj,n));outs=list(lib.get_input_node_output_names_for_material_expression(n))
        assert len(names)==len(sources)==len(outs)
        result.append([(str(pin),index[x.get_name()] if x else None,str(out)) for pin,x,out in zip(names,sources,outs)])
    return result
def check_clone(old,new):
    a,b=expressions(old),expressions(new)
    assert len(a)==len(b) and all(x.get_class()==y.get_class() and tuple(lib.get_material_expression_node_position(x))==tuple(lib.get_material_expression_node_position(y)) for x,y in zip(a,b))
    return a,b
def restore_topology(old,new):
    a,b=check_clone(old,new)
    for i,pin,src,out in plan_rewires(topo(old),topo(new)):
        if src is None:assert lib.disconnect_material_expressions(b[i],pin)
        else:assert lib.connect_material_expressions(b[src],out,b[i],pin)
    assert normalized(topo(old))==normalized(topo(new))
    return a,b

old,new=duplicate(source_function);original,new_nodes=restore_topology(old,new);mapping={x.get_name():y for x,y in zip(original,new_nodes)}
outplan=plan["output"];output=mapping[outplan["node"]]
author=mapping[outplan["source"]]
def new_expression(cls,**props):
    node=lib.create_material_expression_in_function(new,cls)
    assert node
    for k,v in props.items():node.set_editor_property(k,v)
    # UE5.9 Custom constructor inserts an empty InputName placeholder.
    if cls==u.MaterialExpressionCustom:node.set_editor_property("inputs",[])
    return node
local=new_expression(u.MaterialExpressionLocalPosition,included_offsets=u.PositionIncludedOffsets.EXCLUDE_OFFSETS,local_origin=u.LocalPositionOrigin.INSTANCE)
bounds=new_expression(u.MaterialExpressionBounds)  # engine default: instance-local
clock=new_expression(u.MaterialExpressionTime)
phase=new_expression(u.MaterialExpressionPerInstanceRandom)
ratio=new_expression(u.MaterialExpressionCustom,code=f"return max(0.0,InStrength/{float(plan['author_strength_default']):.9g});",output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
lib.add_custom_input(ratio,"InStrength")
assert lib.connect_material_expressions(mapping[plan["strength"]["node"]],plan["strength"]["pin"],ratio,"InStrength")
expr=new_expression(u.MaterialExpressionCustom,code=SHADER,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
inputs=[(author,outplan["source_pin"]),(local,"XYZ"),(bounds,"Min"),(bounds,"Max"),
        (mapping[plan["branch"]["node"]],plan["branch"]["pin"]),(ratio,""),
        (mapping[plan["direction"]["node"]],plan["direction"]["pin"]),(clock,""),(phase,"")]
for key,(node,pin) in zip(SHADER_INPUTS,inputs):
    lib.add_custom_input(expr,key);assert lib.connect_material_expressions(node,pin,expr,key),(key,node,pin)
assert lib.connect_material_expressions(expr,"",output,outplan["input"])
# Verify original function graph intact except one precise authored output
# connection. Existing debug and impostor outputs retain original wiring.
old_topology=topo(old);new_topology=topo(new)
original_index=next(i for i,n in enumerate(original) if n.get_name()==outplan["node"])
assert len(new_topology)>len(old_topology)
assert all(new_topology[i]==old_topology[i] for i in range(len(old_topology)) if i!=original_index)
assert new_topology[original_index][0][1]==expressions(new).index(expr)
# Native exact readback for new graph connections.
input_names=list(lib.get_material_expression_input_names(expr));linked=list(lib.get_inputs_for_material_function_expression(new,expr))
assert [str(x) for x in input_names]==list(SHADER_INPUTS) and linked==[x[0] for x in inputs],([str(x) for x in input_names],[x.get_name() if x else None for x in linked],[x[0].get_name() for x in inputs])
lib.update_material_function(new);assert assets.save_loaded_asset(new,False)
# Only source master clone directs its original SimpleWind call to the new
# function. Restore every original input pin after UE regenerates function IDs.
master,clone=duplicate(source_master)
source_nodes,copy_nodes=check_clone(master,clone)
calls=[node for node in copy_nodes if isinstance(node,u.MaterialExpressionMaterialFunctionCall) and path(node.get_editor_property("material_function"))==source_function]
assert len(calls)==1
assert calls[0].set_material_function(new)
restore_topology(master,clone)
assert master.get_editor_property("use_material_attributes")==clone.get_editor_property("use_material_attributes")
prop=u.MaterialProperty.MP_MATERIAL_ATTRIBUTES
original_root=lib.get_material_property_input_node(master,prop)
copied_root=lib.get_material_property_input_node(clone,prop)
assert original_root and copied_root and source_nodes.index(original_root)==copy_nodes.index(copied_root)
assert lib.get_material_property_input_node_output_name(master,prop)==lib.get_material_property_input_node_output_name(clone,prop)
errors=list(lib.recompile_material(clone));assert not errors,errors
assert assets.save_loaded_asset(clone,False)

# Recursively preserve authored instance ancestry and all non-parent overrides.
copies={source_function:new,source_master:clone}
def overrides(mat):
    result={}
    for prop in ("scalar_parameter_values","vector_parameter_values","texture_parameter_values","static_parameters","base_property_overrides","phys_material"):
        try:result[prop]=re.sub(r" \(0x[0-9a-fA-F]+\)","",str(mat.get_editor_property(prop)))
        except Exception:pass
    return result
def instance(p):
    if p in copies:return copies[p]
    old=u.load_asset(p);assert isinstance(old,u.MaterialInstanceConstant)
    parent=path(old.get_editor_property("parent"))
    assert parent==source_master or parent.startswith("/Game/BlackAlder/Materials/SimpleWind/")
    new_parent=instance(parent)
    old,new=duplicate(p);before=overrides(old);assert overrides(new)==before,p
    lib.set_material_instance_parent(new,new_parent);lib.update_material_instance(new)
    assert new.get_editor_property("parent")==new_parent and overrides(new)==before,p
    for usage in (u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,u.MaterialUsage.MATUSAGE_NANITE):
        assert lib.has_material_usage(new,usage)==lib.has_material_usage(old,usage),(p,usage)
    if p in near_materials:assert lib.has_material_usage(new,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES),p
    assert assets.save_loaded_asset(new,False)
    copies[p]=new;return new
for p in sorted(near_materials):instance(p)
# Native dependency registry audit and exact persisted file hashes.
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.scan_files_synchronous([str(file(runtime(p))) for p in copies],True)
opts=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
checks=[]
for p,new in copies.items():
    target=runtime(p);orig=file(p);derived=file(target);source=files[rel(p)]
    assert orig.is_file() and sha(orig)==source["sha256"],("Original source stage changed",p)
    assert derived.is_file() and sha(derived)!=sha(orig),target
    dependencies=[str(x) for x in registry.get_dependencies(u.Name(target),opts) or []]
    assert not any(x.startswith("/ProceduralVegetationEditor/") for x in dependencies)
    for d in dependencies:
        if not d.startswith("/Script/"):assert assets.does_asset_exist(d) or u.load_asset(d),(target,d)
    row={"package":rel(target),"sha256":sha(derived),"bytes":derived.stat().st_size,"source_sha256":sha(orig),"source_bytes":orig.stat().st_size,"source_package":p,"derived":True,"derivation":"Exact private Alder author material copy with rooted source-mask WPO specialization"}
    files[rel(target)]=row
    checks.append({"source":p,"runtime":target,"sha256":row["sha256"],"source_sha256":row["source_sha256"],"dependency_count":len(dependencies)})
receipt["files"]=list(files.values());receipt["bytes"]=sum(r["bytes"] for r in files.values())
receipt["runtime_alder_wind"]={"source_graph_sha256":plan["simple_sha256"],"shader_sha256":hashlib.sha256(SHADER.encode()).hexdigest(),"direction_units":plan["direction_units"],"actual_source_materials":sorted(near_materials),"preserved_distant_impostors":sorted(distant_materials),"assets":checks,"source_unchanged":True,"author_parameter_overrides_preserved":True,"native_compile_errors":errors}
tmp=rp.with_suffix(".pending");tmp.write_text(json.dumps(receipt,indent=2));tmp.replace(rp)
u.log(f"LANTERN_ALDER_WIND_DERIVATION copied={len(copies)} compile_errors={len(errors)} original_source_unchanged=1")
