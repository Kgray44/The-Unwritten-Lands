"""Read-only native source distant forest impostor wind topology audit.

Run only in the private D: project after the current native worker releases
its slot. Never save or compile the source assets, and keep raw graphs local.
"""
from pathlib import Path
import hashlib,json,os
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root.name=="Wildwood-Lantern-Hollow"
stage=root/"Saved/LanternPrivate"
reference=Path(os.environ.get("UNWRITTEN_LANTERN_REFERENCE",str(Path.home()/"Documents/ChatGPT/The Unwritten Lands/Reach"))).resolve()
palette=json.loads((root/"Tools/Verdant/Lantern/Palette.json").read_text())
lib=u.MaterialEditingLibrary
def package(obj):return obj.get_path_name().split(".")[0]
def sha(path):
    with path.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def props(obj,names):
    result={}
    for name in names:
        try:
            item=obj.get_editor_property(name)
            result[name]=package(item) if isinstance(item,u.Object) else str(item)
        except Exception:pass
    return result
def provenance(pkg):
    rel=Path("Content")/(pkg.removeprefix("/Game/")+".uasset")
    a,b=reference/rel,root/rel
    assert a.is_file() and b.is_file(),pkg
    first,second=sha(a),sha(b)
    assert first==second,("Distant original source package unexpectedly changed",pkg)
    return first
graph_data={}
def graph(obj):
    pkg=package(obj)
    if pkg in graph_data:return
    graph_data[pkg]={"source_sha256":provenance(pkg),"nodes":[]}
    is_material=isinstance(obj,u.Material)
    expressions=list(lib.get_material_expressions(obj) if is_material else lib.get_material_function_expressions(obj))
    for node in expressions:
        names=list(lib.get_material_expression_input_names(node))
        inputs=list(lib.get_inputs_for_material_expression(obj,node) if is_material else lib.get_inputs_for_material_function_expression(obj,node))
        outputs=list(lib.get_input_node_output_names_for_material_expression(node))
        assert len(names)==len(inputs)==len(outputs),(pkg,node.get_name())
        attributes=props(node,("parameter_name","default_value","constant","material_function","collection","period","input_name","output_name","desc"))
        graph_data[pkg]["nodes"].append({"name":node.get_name(),"class":node.get_class().get_name(),"properties":attributes,
            "inputs":[[str(n),v.get_name() if v else None,str(o)] for n,v,o in zip(names,inputs,outputs)]})
        function=attributes.get("material_function")
        if function and function.startswith("/Game/"):
            target=u.load_asset(function);assert target,function
            graph(target)
    if is_material:
        out=lib.get_material_property_input_node(obj,u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        graph_data[pkg]["wpo_output"]=out.get_name() if out else None

rows={}
sections=[]
for role in ("Alder","Sapling"):
    for entry in palette["palette"][role]:
        mesh=u.load_asset(entry["package"]);assert isinstance(mesh,u.StaticMesh)
        for slot,record in enumerate(mesh.get_editor_property("static_materials")):
            mi=record.material_interface
            if mi is None or not package(mi).startswith("/Game/BlackAlder/Materials/Impostor/"):continue
            pkg=package(mi);sections.append({"mesh":entry["package"],"source_slot":slot,"material":pkg})
            if pkg in rows:continue
            chain=[];node=mi
            while isinstance(node,u.MaterialInstance):
                node_pkg=package(node);chain.append({"package":node_pkg,"source_sha256":provenance(node_pkg)})
                node=node.get_editor_property("parent");assert node
            assert isinstance(node,u.Material)
            values={str(k):str(lib.get_material_instance_scalar_parameter_value(mi,k)) for k in lib.get_scalar_parameter_names(mi) if "wind" in str(k).lower()}
            rows[pkg]={"source_chain":chain,"master":package(node),"effective_wind_scalars":values}
            graph(node)
assert len(rows)==6 and sections and graph_data
out={"materials":rows,"sections":sections,"graphs":graph_data,"scope":"Original distant source graph only; no actual rendered near/mid continuity claim."}
(stage/"native-alder-impostor-wind.json").write_text(json.dumps(out,indent=2),encoding="utf8")
u.log(f"LANTERN_DISTANT_WIND_AUDIT materials={len(rows)} sections={len(sections)} graphs={len(graph_data)} read_only=1")
