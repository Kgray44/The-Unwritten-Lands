"""Fresh native editor process; actual authored PBR graph/readback only.
Rendered Studio gameplay qualification remains a separate gate.
"""
import hashlib,json,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioGroundInputs import verify_stage,sha
from StudioGroundEcology import HLSL,PARAMS,TILE_METRES
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.parent==Path(r"D:\UnwrittenLands") and root.name.startswith("WildwoodStudioGroundEcologyAuthor-")
before=verify_stage(root)
folder=root/"Saved/StudioGroundSource";receipt=folder/"ecology-v2-author.json";out=folder/"ecology-v2-fresh.json"
assert not out.exists()
r=json.loads(receipt.read_text(encoding="utf8"))
assert r["status"]=="AUTHORED_PENDING_FRESH_NATIVE" and r["native_compile_errors"]==[]
assert r["source_plan_sha256"]==before["plan_sha256"] and r["old_material_unchanged"]
expected={name.replace("Moss","MossLitter",1) if name.startswith("Moss") else name:path for name,path in before["texture_bindings"].items()}
expected.update({"GreenMossBase":"/Game/Foundry/StudioTerrain/EcologyV2/T_Moss001Base","GreenMossNormal":"/Game/Foundry/StudioTerrain/EcologyV2/T_Moss001Normal","GreenMossORH":"/Game/Foundry/StudioTerrain/EcologyV2/T_Moss001ORH"})
assert r["texture_bindings"]==expected
assert r["shader_sha256"]==hashlib.sha256(HLSL.encode()).hexdigest()
for row in r["files"]:
    p=root/row["package"];assert sha(p)==row["sha256"] and p.stat().st_size==row["bytes"]
master=u.load_asset("/Game/Foundry/StudioTerrain/EcologyV2/M_WildwoodStudioGroundEcologyV2")
mi=u.load_asset("/Game/Foundry/StudioTerrain/EcologyV2/MI_WildwoodStudioGroundEcologyV2")
lib=u.MaterialEditingLibrary;props=u.MaterialProperty
assert isinstance(master,u.Material) and isinstance(mi,u.MaterialInstanceConstant) and mi.get_editor_property("parent")==master
assert master.get_editor_property("blend_mode")==u.BlendMode.BLEND_OPAQUE
assert master.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_DEFAULT_LIT
assert master.get_editor_property("tangent_space_normal") and not master.get_editor_property("two_sided")
custom=lib.get_material_property_input_node(master,props.MP_BASE_COLOR)
assert isinstance(custom,u.MaterialExpressionCustom) and custom.get_editor_property("code")==HLSL
assert all(lib.get_material_property_input_node(master,p)==custom for p in (props.MP_NORMAL,props.MP_ROUGHNESS,props.MP_AMBIENT_OCCLUSION))
assert not any(lib.get_material_property_input_node(master,p) for p in (props.MP_WORLD_POSITION_OFFSET,props.MP_PIXEL_DEPTH_OFFSET,props.MP_EMISSIVE_COLOR))
pins=list(lib.get_material_expression_input_names(custom));expected_pins={"UV0","Moisture","Canopy","Rock","Exposure",*PARAMS,*expected}
assert len(pins)==len(expected_pins)==28 and set(pins)==expected_pins,pins
for name,value in PARAMS.items():assert abs(lib.get_material_instance_scalar_parameter_value(mi,name)-value)<1e-5
for name,path in expected.items():
    tex=u.load_asset(path);assert isinstance(tex,u.Texture2D) and lib.get_material_instance_texture_parameter_value(mi,name)==tex,name
    assert tex.get_editor_property("srgb")==name.endswith("Base")
    if name.endswith("Normal"):assert tex.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_NORMALMAP
    elif name.endswith("ORH"):assert tex.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_MASKS
    assert tex.get_editor_property("address_x")==u.TextureAddress.TA_WRAP and tex.get_editor_property("address_y")==u.TextureAddress.TA_WRAP
    if name=="GreenMossNormal":assert not tex.get_editor_property("flip_green_channel")
old=json.loads((folder/"author.json").read_text(encoding="utf8"))
for item in old["files"]:assert sha(root/item["package"])==item["sha256"]
errors=list(lib.recompile_material(master));assert not errors
assert verify_stage(root)==before
# No save in fresh process. Files must still match actual author receipt.
for row in r["files"]:assert sha(root/row["package"])==row["sha256"]
result={"status":"FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER","author_sha256":sha(receipt),"texture_count":18,
        "parameters":PARAMS,"shader_sha256":r["shader_sha256"],"tile_metres":TILE_METRES,"native_compile_errors":errors,
        "publication_authority":False,"release_eligible":False}
with out.open("x",encoding="utf8") as stream:json.dump(result,stream,indent=2)
u.log("STUDIO_GROUND_ECOLOGY_FRESH VERIFIED actual_texture_count=18 gameplay_render_pending=1")
