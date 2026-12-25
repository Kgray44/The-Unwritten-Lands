"""Native UE editor author for the independent Studio PBR material.

No original asset edits, no references from ordinary Wildwood. Run only on
the dedicated private Studio project after StudioGroundInputs admission.
Fresh native verification is separate; authoring alone is not qualification.
"""
import hashlib
import json
import sys
from pathlib import Path
import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioGroundInputs import verify_stage,sha
from StudioTileableRockMaterial import HLSL,PARAMS,LAYERS,TILE_METRES
from StudioTileableRockInputs import verify_sources,verify_wires,check_texture,effective_rock_sources,CACHE,FOLDER,MASTER,INSTANCE,PLAN
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
inputs,plan,bindings=verify_sources(root)
folder=FOLDER;master_path=MASTER;instance_path=INSTANCE
evidence=root/"Saved/StudioTileableRock/author.json"
assert not evidence.parent.exists();evidence.parent.mkdir()
ea=u.EditorAssetLibrary;lib=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
assert not evidence.exists() and not ea.does_asset_exist(master_path) and not ea.does_asset_exist(instance_path)
# Native texture encoding and wrap verification before creating any shader.
actual={}
for parameter,row in plan["bindings"].items():
    path=folder+"/"+row["name"];assert not ea.does_asset_exist(path)
    task=u.AssetImportTask()
    for k,v in dict(filename=str(CACHE/row["source"]["file"]),destination_path=folder,destination_name=row["name"],automated=True,replace_existing=False,save=False).items():task.set_editor_property(k,v)
    tools.import_asset_tasks([task]);tex=u.load_asset(path)
    assert isinstance(tex,u.Texture2D)
    tex.set_editor_property("srgb",parameter.endswith("Base"))
    tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_NORMALMAP if parameter.endswith("Normal") else u.TextureCompressionSettings.TC_MASKS if parameter.endswith("ORH") else u.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property("address_x",u.TextureAddress.TA_WRAP);tex.set_editor_property("address_y",u.TextureAddress.TA_WRAP)
    if parameter.endswith("Normal"):tex.set_editor_property("flip_green_channel",False)
    check_texture(u,tex,parameter,path);assert ea.save_loaded_asset(tex,False)
for name,path in bindings.items():
    tex=u.load_asset(path);assert isinstance(tex,u.Texture2D),path
    base=name.endswith("Base");normal=name.endswith("Normal")
    compression=tex.get_editor_property("compression_settings")
    assert tex.get_editor_property("srgb")==base,path
    if normal:assert compression==u.TextureCompressionSettings.TC_NORMALMAP,path
    elif not base:assert compression==u.TextureCompressionSettings.TC_MASKS,path
    assert tex.get_editor_property("address_x")==u.TextureAddress.TA_WRAP and tex.get_editor_property("address_y")==u.TextureAddress.TA_WRAP,path
    check_texture(u,tex,name,path)
    actual[name]=tex
assert len(actual)==15
assert ea.make_directory(folder) or ea.does_directory_exist(folder)
master=tools.create_asset("M_WildwoodStudioGroundTileableRock",folder,u.Material,u.MaterialFactoryNew())
assert isinstance(master,u.Material)
master.set_editor_property("material_domain",u.MaterialDomain.MD_SURFACE)
master.set_editor_property("blend_mode",u.BlendMode.BLEND_OPAQUE)
master.set_editor_property("shading_model",u.MaterialShadingModel.MSM_DEFAULT_LIT)
master.set_editor_property("two_sided",False)
master.set_editor_property("tangent_space_normal",True)

def node(cls,x,y,**props):
    expr=lib.create_material_expression(master,cls,x,y)
    assert expr,cls
    for k,v in props.items():expr.set_editor_property(k,v)
    return expr
custom=node(u.MaterialExpressionCustom,1500,0,code=HLSL,description="Studio normalized height-aware PBR")
custom.set_editor_property("output_type",u.CustomMaterialOutputType.CMOT_FLOAT3)
initial=list(custom.get_editor_property("inputs"))
assert len(initial)==1 and str(initial[0].get_editor_property("input_name")).casefold() in ("none","")
custom.set_editor_property("inputs",[]);assert len(custom.get_editor_property("inputs"))==0
def link(expr,out,name):
    assert lib.add_custom_input(custom,name)>=0;assert lib.connect_material_expressions(expr,out,custom,name),name
uv=node(u.MaterialExpressionTextureCoordinate,0,0,coordinate_index=0)
vertex=node(u.MaterialExpressionVertexColor,0,180)
link(uv,"","UV0")
for name,pin in (("Moisture","R"),("Canopy","G"),("Rock","B"),("Exposure","A")):
    link(vertex,pin,name)
for i,(name,value) in enumerate(PARAMS.items()):
    expr=node(u.MaterialExpressionScalarParameter,0,350+i*150,parameter_name=name,default_value=value)
    link(expr,"",name)
for i,(name,tex) in enumerate(actual.items()):
    sampler=u.MaterialSamplerType.SAMPLERTYPE_COLOR if name.endswith("Base") else (
        u.MaterialSamplerType.SAMPLERTYPE_NORMAL if name.endswith("Normal") else u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    expr=node(u.MaterialExpressionTextureObjectParameter,400+(i//5)*350,150+(i%5)*180,
              parameter_name=name,texture=tex,sampler_type=sampler)
    link(expr,"",name)
props=u.MaterialProperty
for output,typ,prop in (("SurfaceNormal",u.CustomMaterialOutputType.CMOT_FLOAT3,props.MP_NORMAL),
                        ("SurfaceRough",u.CustomMaterialOutputType.CMOT_FLOAT1,props.MP_ROUGHNESS),
                        ("SurfaceAO",u.CustomMaterialOutputType.CMOT_FLOAT1,props.MP_AMBIENT_OCCLUSION)):
    lib.add_custom_output(custom,output,typ);assert lib.connect_material_property(custom,output,prop)
assert lib.connect_material_property(custom,"",props.MP_BASE_COLOR)
for prop,value in ((props.MP_METALLIC,0.),(props.MP_SPECULAR,.5)):
    expr=node(u.MaterialExpressionConstant,1150,850 if value==0 else 1000,r=value)
    assert lib.connect_material_property(expr,"",prop)
# Geometric depth comes from the physical Studio mesh; no WPO/PDO/emissive.
assert not lib.get_material_property_input_node(master,props.MP_WORLD_POSITION_OFFSET)
assert not lib.get_material_property_input_node(master,props.MP_PIXEL_DEPTH_OFFSET)
assert not lib.get_material_property_input_node(master,props.MP_EMISSIVE_COLOR)
assert len(lib.get_material_expression_input_names(custom))==23
assert set(lib.get_material_expression_input_names(custom))=={"UV0","Moisture","Canopy","Rock","Exposure",*PARAMS,*actual}
wire_receipt=verify_wires(u,lib,master,custom,PARAMS,actual)
lib.layout_material_expressions(master)
errors=list(lib.recompile_material(master));assert not errors,errors
mi=tools.create_asset("MI_WildwoodStudioGroundTileableRock",folder,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
assert isinstance(mi,u.MaterialInstanceConstant)
lib.set_material_instance_parent(mi,master)
lib.update_material_instance(mi)
assert mi.get_editor_property("parent")==master
for name,value in PARAMS.items():assert abs(lib.get_material_instance_scalar_parameter_value(mi,name)-value)<1e-5
for name,tex in actual.items():assert lib.get_material_instance_texture_parameter_value(mi,name)==tex
assert ea.save_loaded_asset(master,False) and ea.save_loaded_asset(mi,False)
after=verify_sources(root);assert after==(inputs,plan,bindings)
def row(path):
    rel="Content/"+path.removeprefix("/Game/")+".uasset";f=root/rel
    assert f.is_file()
    return {"package":rel,"sha256":sha(f),"bytes":f.stat().st_size}
result={"status":"AUTHORED_PENDING_FRESH_NATIVE","publication_authority":False,"release_eligible":False,
        "source_plan_sha256":inputs["plan_sha256"],"shader_sha256":hashlib.sha256(HLSL.encode()).hexdigest(),
        "texture_bindings":bindings,"source_provenance_sha256":plan["provenance_sha256"],"native_wires":wire_receipt,"source_height_provenance":effective_rock_sources(inputs,plan,bindings),
        "actual_inputs_before_after_equal":True,"texture_count":len(actual),"parameters":PARAMS,"tile_metres":TILE_METRES,
        "files":[row(master_path),row(instance_path),*[row(folder+"/"+x["name"]) for x in plan["bindings"].values()]],"cook_roots":[folder],
        "native_compile_errors":errors,"geometry_displacement":False,"raw_scans_untinted":True}
with evidence.open("x",encoding="utf8") as stream:json.dump(result,stream,indent=2)
u.log("STUDIO_TILEABLE_ROCK_AUTHOR COMPLETE private_assets=5 actual_scan_layers=5 no_geometry_displacement=1")
