"""Read-only native source wind graph, parameter, and authored mesh audit.
Run in private D: workspace only, never save assets or publish graph data.
The output is local evidence for choosing direction units and true masked
branch/crown deformation without replacing real source geometry.
"""
from pathlib import Path
import hashlib,json,os,unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root.name=="Wildwood-Lantern-Hollow"
stage=root/"Saved/LanternPrivate"
manifest=json.loads((root/"Tools/Verdant/Lantern/Palette.json").read_text())
lib=u.MaterialEditingLibrary
prefix="/Game/MSPresets/MS_Foliage_Material/"
paths=[prefix+"MaterialFunctions/Foliage/"+x for x in ("MF_SimpleWind","MF_WindGust","MF_GenerateBranchMask","MF_AdvancedWind","MF_AdvancedWind_Level")]+[prefix+"MasterMaterials/MA_Foliage"]
source_root=Path(os.environ.get("UNWRITTEN_LANTERN_REFERENCE",str(Path.home()/"Documents/ChatGPT/The Unwritten Lands/Reach"))).resolve()
def path(o):return o.get_path_name().split(".")[0] if o else None
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def prop(o,name):
    try:
        x=o.get_editor_property(name)
        if isinstance(x,u.Object): return path(x)
        if isinstance(x,(str,int,float,bool)):return x
        return str(x)
    except Exception:return None
def graph(package):
    obj=u.load_asset(package);assert obj,package
    nodes=list(lib.get_material_expressions(obj) if isinstance(obj,u.Material) else lib.get_material_function_expressions(obj))
    result=[]
    for n in nodes:
        names=list(lib.get_material_expression_input_names(n))
        inputs=list(lib.get_inputs_for_material_expression(obj,n) if isinstance(obj,u.Material) else lib.get_inputs_for_material_function_expression(obj,n))
        outputs=list(lib.get_input_node_output_names_for_material_expression(n))
        assert len(names)==len(inputs)==len(outputs),(package,n.get_name())
        attrs={}
        for key in ("parameter_name","constant","default_value","period","material_function","collection","r","g","b","a","use_preview_value_as_default","input_name","output_name","desc","const_a","const_b","const_rotation_angle","const_normalized_rotation_axis","const_pivot_point","const_position","position_transform_source","position_transform_type"):
            value=prop(n,key)
            if value is not None:attrs[key]=value
        result.append({"node":n.get_name(),"class":n.get_class().get_name(),"props":attrs,
            "inputs":[[str(k),v.get_name() if v else None,str(out)] for k,v,out in zip(names,inputs,outputs)]})
    f=Path("Content")/(package.removeprefix("/Game/")+".uasset")
    return {"package":package,"source_sha256":sha(source_root/f),"runtime_sha256":sha(root/f),"nodes":result}
collection=u.load_asset(prefix+"MaterialParameterCollection/MPC_GlobalFoliageActor")
assert isinstance(collection,u.MaterialParameterCollection)
scalar={}
for key in collection.get_scalar_parameter_names():
    scalar[str(key)]=str(collection.get_scalar_parameter_default_value(key))
vector={}
for key in collection.get_vector_parameter_names():
    vector[str(key)]=str(collection.get_vector_parameter_default_value(key))
meshes=[];materials={}
for role in ("Alder","Sapling"):
    for entry in manifest["palette"][role]:
        pkg=entry["package"];mesh=u.load_asset(pkg);assert isinstance(mesh,u.StaticMesh)
        slots=[slot.material_interface for slot in mesh.get_editor_property("static_materials")]
        assert all(slots),pkg
        meshes.append({"package":pkg,"role":role,"materials":[path(x) for x in slots],"bounds":str(mesh.get_bounds())})
        for mat in slots:
            key=path(mat)
            if key in materials:continue
            names=list(lib.get_scalar_parameter_names(mat))
            values={}
            for n in names:
                if any(x in str(n).lower() for x in ("wind","branch","pivot","animation","mask")):
                    values[str(n)]=str(lib.get_material_instance_scalar_parameter_value(mat,n))
            switches={}
            try:
                for n in lib.get_static_switch_parameter_names(mat):
                    if any(x in str(n).lower() for x in ("wind","branch","pivot","animation","mask")):
                        switches[str(n)]=str(lib.get_material_instance_static_switch_parameter_value(mat,n))
            except Exception as exc:switches["audit_error"]=str(exc)
            materials[key]={"parent":path(mat.get_editor_property("parent")),"scalars":values,"switches":switches,"blend":str(mat.get_blend_mode())}
assert len(meshes)>=17 and len(materials)>=6
out={"graphs":[graph(p) for p in paths],"scalar_collection":scalar,"vector_collection":vector,"meshes":meshes,"materials":materials}
(stage/"native-alder-wind.json").write_text(json.dumps(out,indent=2))
u.log(f"LANTERN_ALDER_WIND_AUDIT meshes={len(meshes)} original_materials={len(materials)} graphs={len(paths)} read_only=1")
