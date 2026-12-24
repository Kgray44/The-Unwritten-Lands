"""Private read-only actual opaque needle representation & parent graph audit."""
import hashlib,json
from pathlib import Path
import unreal as u
ROOT=Path(r"D:\UnwrittenLands")
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==ROOT/"LanternRayProxyStudy"
out=root/"Saved/LanternNeedleRepresentationReasons"
assert not out.exists()
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
source=root/"Content/Foundry/LanternRTProxy/SM_RT_SKM_Branch_Norway_Spruce_04.uasset"
receipt=root/"Saved/LanternPrivate/receipt.json"
prior=ROOT/"Evidence/lantern-opacity-reason-readback-post335-result.json"
assert sha(source)=="940ca75001a0d5ac97783656ba76d471551c5fff26a9cb223e40d693f28fcf57"
assert sha(receipt)=="865dead3ec846b692ea805510d7ea131fa294e75fc11a71ce1b8c69ec3c9e756"
assert sha(prior)=="58bde5051ddcee6368969ce7ca0fd86007eabc2e878b06d67b530c38db9c3de6"
r=json.loads(receipt.read_text());old=json.loads(prior.read_text())
assert old["status"]=="MEASURED_GATE_REJECTION"
assert old["native_rejection_reasons"]==["LANTERN_OPACITY_REJECT n=512 reason=material_identity_or_blend"]
rows={x["package"]:x for x in r["files"]}
checked={}
lib=u.MaterialEditingLibrary
def exact(p,digest):
    assert p.is_file() and sha(p)==digest,str(p)
    checked[str(p)]=digest
def package_path(obj):return obj.get_path_name().split(".",1)[0]
def checked_asset(obj):
    rel="Content/"+package_path(obj).removeprefix("/Game/")+".uasset"
    row=rows[rel];exact(root/rel,row["sha256"])
    return row

foliage=u.load_asset("/Game/Megaplant_Library/Tree_Norway_Spruce/Materials/MI_Norway_Spruce_Foliage_01")
assert isinstance(foliage,u.MaterialInstanceConstant)
derived=checked_asset(foliage)
owned=Path(r"C:\Users\kkids\Documents\ChatGPT\The Unwritten Lands\Reach")/derived["package"]
exact(owned,derived["source_sha256"])
# Original MI has same package path, so it cannot coexist with its derived
# counterpart in this project. Hash exact original bytes, not pretend loaded.
raw=[]
m=foliage
while isinstance(m,u.MaterialInstanceConstant):
    checked_asset(m)
    b=m.get_editor_property("base_property_overrides")
    raw.append({"path":package_path(m),"raw_override_blend":bool(b.get_editor_property("override_blend_mode")),
                "raw_blend":str(b.get_editor_property("blend_mode")),
                "raw_override_clip":bool(b.get_editor_property("override_opacity_mask_clip_value")),
                "raw_clip":b.get_editor_property("opacity_mask_clip_value"),
                "raw_override_two_sided":bool(b.get_editor_property("override_two_sided")),
                "raw_two_sided":bool(b.get_editor_property("two_sided"))})
    m=m.get_editor_property("parent")
    assert m and len(raw)<8
assert isinstance(m,u.Material)
parent=checked_asset(m)
raw.append({"path":package_path(m),"raw_blend":str(m.get_editor_property("blend_mode")),
            "raw_clip":m.get_editor_property("opacity_mask_clip_value"),"raw_two_sided":bool(m.get_editor_property("two_sided"))})
switch=lib.get_material_instance_static_switch_parameter_value(foliage,"DefaultLit Trunk")
assert isinstance(switch,bool),switch
rootnode=lib.get_material_property_input_node(m,u.MaterialProperty.MP_MATERIAL_ATTRIBUTES)
assert isinstance(rootnode,u.MaterialExpressionStaticSwitchParameter)
assert str(rootnode.get_editor_property("parameter_name"))=="DefaultLit Trunk"
names=list(lib.get_material_expression_input_names(rootnode));linked=list(lib.get_inputs_for_material_expression(m,rootnode))
assert len(names)==len(linked)
branches={str(name):node.get_editor_property("material_function") for name,node in zip(names,linked)
          if isinstance(node,u.MaterialExpressionMaterialFunctionCall)}
assert set(branches)=={"True","False"},branches
plugin=Path(u.Paths.convert_relative_path_to_full(u.Paths.engine_plugins_dir()))/"Experimental/ProceduralVegetationEditor/Content"
def original_for(row):
    original=row["source_package"]
    exact(plugin/(original.removeprefix("/ProceduralVegetationEditor/")+".uasset"),row["source_sha256"])
    return original

def graph_summary(function):
    nodes=list(lib.get_material_function_expressions(function))
    outputs=[node for node in nodes if isinstance(node,u.MaterialExpressionFunctionOutput) and str(node.get_editor_property("output_name"))=="Material Attributes"]
    assert len(outputs)==1
    output=list(lib.get_inputs_for_material_function_expression(function,outputs[0]))
    assert len(output)==1 and isinstance(output[0],u.MaterialExpressionSetMaterialAttributes)
    setter=output[0];names=[str(name) for name in lib.get_material_expression_input_names(setter)]
    inputs=list(lib.get_inputs_for_material_function_expression(function,setter))
    pins=list(lib.get_input_node_output_names_for_material_expression(setter))
    assert len(names)==len(inputs)==len(pins) and len(set(names))==len(names)
    return {"function":package_path(function),"attribute_inputs":{name:{"connected":bool(inp),"node":inp.get_class().get_name() if inp else None,"output":str(pin)}
             for name,inp,pin in zip(names,inputs,pins)}}

original_master_path=original_for(parent)
# Plugin source bytes are verified; only load if it's actually mounted in
# this isolated commandlet. No plugin/config modification for this audit.
original_master=u.load_asset(original_master_path)
graphs={}
for branch,function in branches.items():
    row=checked_asset(function);original_path=original_for(row)
    summary=graph_summary(function)
    original_fn=u.load_asset(original_path) if original_master else None
    original_summary=graph_summary(original_fn) if original_fn else None
    summary["original_source_sha256"]=row["source_sha256"]
    summary["original_graph_loaded"]=bool(original_summary)
    summary["original_graph"]=original_summary
    summary["identical_attribute_links"]=bool(original_summary and original_summary["attribute_inputs"]==summary["attribute_inputs"])
    graphs[branch]=summary
# Preserve independently proven actual material graph before requesting
# geometry; a later geometry reject must not discard real parent-chain evidence.
for p,digest in checked.items():assert sha(Path(p))==digest
out.mkdir()
material={"status":"MEASURED_MATERIAL_PROVENANCE","release_eligible":False,"publication_authority":False,
          "exact_prior_rejection_sha256":sha(prior),"original_instance_bytes_verified":True,"original_instance_loaded":False,
          "original_master_loaded":bool(original_master),"derived_parent_chain":raw,"selected_defaultlit_trunk":switch,
          "graphs":graphs,"checked_packages":checked}
material_file=out/"material-provenance.json"
with material_file.open("x",encoding="utf8") as f:json.dump(material,f,indent=2)
material_sha=sha(material_file)
u.log("LANTERN_NEEDLE_MATERIAL COMPLETE independent=1 no_save=1")
mesh=u.load_asset("/Game/Foundry/LanternRTProxy/SM_RT_SKM_Branch_Norway_Spruce_04")
assert isinstance(mesh,u.StaticMesh)
native=u.LanternOpacityReadback.inspect_branch_representation(mesh)
geometry=json.loads(native) if native else {"reason":"native_json_unavailable","source_geometry_verified":False,"representation_complete":False}
# Explicitly separate successful measured representation, partial actual
# geometry/source, and material-only scope. No missing buffer substitution.
if geometry.get("foliage_effective_blend") not in (None,0):
    status="MEASURED_SCOPE_REJECTION"
elif geometry.get("representation_complete") is True:
    assert geometry.get("source_geometry_verified") is True and geometry["foliage_effective_blend"]==0
    assert geometry["source_foliage_triangles"]==113911 and geometry["source_bark_triangles"]==130071
    assert geometry.get("render_fallback_measured") is True and geometry.get("actual_rt_proxy_buffer_measured") is True
    status="MEASURED_READ_ONLY_REPRESENTATION"
elif geometry.get("source_geometry_verified") is True:
    assert geometry["source_foliage_triangles"]==113911 and geometry["source_bark_triangles"]==130071
    status="MEASURED_SOURCE_GEOMETRY_PARTIAL"
else:status="MEASURED_MATERIAL_ONLY"
for p,digest in checked.items():assert sha(Path(p))==digest
assert sha(source)=="940ca75001a0d5ac97783656ba76d471551c5fff26a9cb223e40d693f28fcf57"
assert sha(receipt)=="865dead3ec846b692ea805510d7ea131fa294e75fc11a71ce1b8c69ec3c9e756"
assert sha(material_file)==material_sha
with (out/"representation.json").open("x",encoding="utf8") as f:
    json.dump({"status":status,"release_eligible":False,"publication_authority":False,
               "material_provenance_sha256":material_sha,"exact_prior_rejection_sha256":sha(prior),
               "original_instance_loaded":False,"original_master_loaded":bool(original_master),
               "selected_defaultlit_trunk":switch,"geometry":geometry},f,indent=2)
u.log(f"LANTERN_NEEDLE_READONLY COMPLETE status={status} reason={geometry['reason']} no_save=1 no_mask=1")
