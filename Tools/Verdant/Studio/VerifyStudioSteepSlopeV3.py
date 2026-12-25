"""Fresh native editor process; actual authored PBR graph/readback only.
Rendered Studio gameplay qualification remains a separate gate.
"""
import hashlib,json,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioGroundInputs import verify_stage,sha
from StudioSteepSlopeV3Material import HLSL,PARAMS,TILE_METRES,STEEP_TILE_METRES
from StudioSteepSlopeGraphV3 import verify_wires,author_wires_match
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
before=verify_stage(root)
assert root.name=="WildwoodStudioSteepSlopeV3Author"
folder=root/"Saved/StudioSteepSlopeV3";receipt=folder/"author.json";out=folder/"fresh.json"
assert not out.exists()
r=json.loads(receipt.read_text(encoding="utf8"))
assert r["status"]=="AUTHORED_PENDING_FRESH_NATIVE" and r["native_compile_errors"]==[]
assert r["source_plan_sha256"]==before["plan_sha256"] and r["texture_bindings"]==before["texture_bindings"]
assert r["shader_sha256"]==hashlib.sha256(HLSL.encode()).hexdigest()
for row in r["files"]:
    p=root/row["package"];assert sha(p)==row["sha256"] and p.stat().st_size==row["bytes"]
master=u.load_asset("/Game/Foundry/StudioTerrain/SteepSlopeV3/M_WildwoodStudioGroundSteepSlopeV3")
mi=u.load_asset("/Game/Foundry/StudioTerrain/SteepSlopeV3/MI_WildwoodStudioGroundSteepSlopeV3")
lib=u.MaterialEditingLibrary;props=u.MaterialProperty
assert isinstance(master,u.Material) and isinstance(mi,u.MaterialInstanceConstant) and mi.get_editor_property("parent")==master
assert master.get_editor_property("blend_mode")==u.BlendMode.BLEND_OPAQUE
assert master.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_DEFAULT_LIT
assert master.get_editor_property("tangent_space_normal") and not master.get_editor_property("two_sided")
custom=lib.get_material_property_input_node(master,props.MP_BASE_COLOR)
assert isinstance(custom,u.MaterialExpressionCustom) and custom.get_editor_property("code")==HLSL
assert all(lib.get_material_property_input_node(master,p)==custom for p in (props.MP_NORMAL,props.MP_ROUGHNESS,props.MP_AMBIENT_OCCLUSION))
assert not any(lib.get_material_property_input_node(master,p) for p in (props.MP_WORLD_POSITION_OFFSET,props.MP_PIXEL_DEPTH_OFFSET,props.MP_EMISSIVE_COLOR))
actual={name:u.load_asset(path) for name,path in before["texture_bindings"].items()}
wires=verify_wires(u,lib,master,custom,PARAMS,actual)
assert author_wires_match(wires,r["native_wires"])
for name,value in PARAMS.items():assert abs(lib.get_material_instance_scalar_parameter_value(mi,name)-value)<1e-5
dimensions={}
for name,path in before["texture_bindings"].items():
    tex=u.load_asset(path)
    assert isinstance(tex,u.Texture2D) and lib.get_material_instance_texture_parameter_value(mi,name)==tex,name
    base=name.endswith("Base");normal=name.endswith("Normal")
    assert tex.get_editor_property("srgb")==base,path
    compression=tex.get_editor_property("compression_settings")
    if normal:assert compression==u.TextureCompressionSettings.TC_NORMALMAP,path
    elif not base:assert compression==u.TextureCompressionSettings.TC_MASKS,path
    assert tex.get_editor_property("address_x")==u.TextureAddress.TA_WRAP and tex.get_editor_property("address_y")==u.TextureAddress.TA_WRAP,path
    # Native Texture2D methods, not guessed source image dimensions.
    dimensions[name]=[tex.blueprint_get_size_x(),tex.blueprint_get_size_y()]
    assert min(dimensions[name])>0,path
errors=list(lib.recompile_material(master));assert not errors
assert verify_stage(root)==before
# No save in fresh process. Files must still match actual author receipt.
for row in r["files"]:assert sha(root/row["package"])==row["sha256"]
result={"status":"FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER","author_sha256":sha(receipt),"texture_count":15,
        "native_wires":wires,"native_texture_dimensions":dimensions,"parameters":PARAMS,"shader_sha256":r["shader_sha256"],"tile_metres":TILE_METRES,"steep_tile_metres":STEEP_TILE_METRES,"native_compile_errors":errors,
        "publication_authority":False,"release_eligible":False}
with out.open("x",encoding="utf8") as stream:json.dump(result,stream,indent=2)
u.log("STUDIO_STEEP_SLOPE_V3_FRESH VERIFIED actual_texture_count=15 gameplay_render_pending=1")
