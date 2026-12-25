"""Private native authored photographic humid-floor master; independent fresh verification."""
import hashlib,json,os,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioGroundInputs import sha
from NativeStudioGroundEcologyV3 import existing,texture_checks
from StudioGroundEcologyV3 import HLSL as OLD_HLSL,PARAMS as OLD_PARAMS
from StudioHumidForestFloorMaterial import HLSL,PARAMS
from StudioDuffTileableRockMaterial import ROCK_BINDINGS
ROOT=Path(r"D:\UnwrittenLands");root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==ROOT/"WildwoodStudioHumidForestFloorAuthor"
mode=os.environ.get("STUDIO_HUMID_FLOOR_MODE");assert mode in ("author","fresh")
folder=root/"Saved/StudioHumidFloor";out=folder/(mode+".json");assert not out.exists()
OLD="/Game/Foundry/StudioTerrain/EcologyV3/M_WildwoodStudioGroundEcologyV3"
NEW="/Game/Foundry/StudioTerrain/HumidForestFloor/M_WildwoodStudioHumidForestFloor"
ROCK_SHA={"RockBase":"ac09c39fccd9deaf7c65c9a3a33db2e091a4f573906ef1c766926a4199b76d41","RockNormal":"1a160881eea4994896ed333edaeba476a828715d614bb03d88b05e0d9c896444","RockORH":"511ca960ddc166fc61ea641b9eb202cd11c91a711653d0afd5e2cfb355f0a8ac"}
ea=u.EditorAssetLibrary;lib=u.MaterialEditingLibrary;P=u.MaterialProperty

def physical(p):return root/("Content/"+p.removeprefix("/Game/")+".uasset")
def validate(master,tex,params,code):
    assert isinstance(master,u.Material) and master.get_editor_property("blend_mode")==u.BlendMode.BLEND_OPAQUE and master.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_DEFAULT_LIT and master.get_editor_property("tangent_space_normal") and not master.get_editor_property("two_sided")
    custom=lib.get_material_property_input_node(master,P.MP_BASE_COLOR);assert isinstance(custom,u.MaterialExpressionCustom) and custom.get_editor_property("code").replace("\r","")==code
    assert all(lib.get_material_property_input_node(master,p)==custom for p in (P.MP_NORMAL,P.MP_ROUGHNESS,P.MP_AMBIENT_OCCLUSION))
    assert not any(lib.get_material_property_input_node(master,p) for p in (P.MP_WORLD_POSITION_OFFSET,P.MP_PIXEL_DEPTH_OFFSET,P.MP_EMISSIVE_COLOR))
    names=[str(x) for x in lib.get_material_expression_input_names(custom)];nodes=list(lib.get_inputs_for_material_expression(master,custom));outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(custom)]
    assert len(names)==len(nodes)==len(outputs)==29 and set(names)=={"UV0","Moisture","Canopy","Rock","Exposure",*params,*tex}
    wire={k:(v,q) for k,v,q in zip(names,nodes,outputs)};colors={"Moisture":"R","Canopy":"G","Rock":"B","Exposure":"A"}
    for n,(v,q) in wire.items():
        assert v is not None
        if n in tex:assert isinstance(v,u.MaterialExpressionTextureObjectParameter) and str(v.get_editor_property("parameter_name"))==n and v.get_editor_property("texture")==tex[n]
        elif n in params:assert isinstance(v,u.MaterialExpressionScalarParameter) and str(v.get_editor_property("parameter_name"))==n and abs(v.get_editor_property("default_value")-params[n])<1e-5
        elif n in colors:assert isinstance(v,u.MaterialExpressionVertexColor) and q==colors[n]
        else:assert isinstance(v,u.MaterialExpressionTextureCoordinate) and v.get_editor_property("coordinate_index")==0
    return custom,wire,dict(custom_wires=len(wire),texture_count=len(tex),nonrock_texture_count=15,rock_texture_count=3,scalar_count=len(params),actual_uv="UV0",hlsl_sha256=hashlib.sha256(code.encode()).hexdigest(),displacement=False)

def originals():
    before,bindings=existing(root);assert sha(physical(OLD))=="f18c2245e7d05085d08735c8be7c59b478ba35d28265580e35ed4b10cbd7548f"
    for path,pin in ((root/"Saved/StudioGroundSource/ecology-v3-author.json","f70f5e5a98eb2d584778fd29ed4228120664e6ac50f60c16b1c31c95912a6047"),(root/"Saved/StudioGroundSource/ecology-v3-fresh.json","e0164b08ff85fed4b3807e68f693f174810d73ede05db07f6dbe34d297dd9a56")):assert sha(path)==pin
    for n,p in ROCK_BINDINGS.items():assert sha(physical(p))==ROCK_SHA[n]
    original=texture_checks(u,bindings);expected=texture_checks(u,{**bindings,**ROCK_BINDINGS})
    assert sum(original[k]!=expected[k] for k in original)==3
    for n,p in {**bindings,**ROCK_BINDINGS}.items():
        tags={str(k):str(v) for k,v in ea.get_tag_values(p).items()};assert tags.get("Dimensions")==("4096x4096" if n.startswith("Soil") else "2048x2048"),(n,tags.get("Dimensions"))
    validate(u.load_asset(OLD),original,OLD_PARAMS,OLD_HLSL)
    return before,original,expected
before,original,expected=originals()
if mode=="author":
    assert not folder.exists() and not ea.does_asset_exist(NEW);folder.mkdir()
    dest=NEW.rsplit("/",1)[0];assert ea.make_directory(dest) or ea.does_directory_exist(dest)
    master=ea.duplicate_asset(OLD,NEW);custom,wire,_=validate(master,original,OLD_PARAMS,OLD_HLSL)
    for n in ROCK_BINDINGS:wire[n][0].set_editor_property("texture",expected[n])
    for n,value in PARAMS.items():wire[n][0].set_editor_property("default_value",value)
    custom.set_editor_property("code",HLSL)
else:
    prior=json.loads((folder/"author.json").read_bytes());assert prior["status"]=="AUTHORED_PENDING_FRESH_NATIVE" and sha(physical(NEW))==prior["asset"]["sha256"]
    master=u.load_asset(NEW)
_,_,proof=validate(master,expected,PARAMS,HLSL)
errors=list(lib.recompile_material(master));assert not errors,errors
if mode=="author":assert ea.save_loaded_asset(master,False)
f=physical(NEW);row=dict(package=f.relative_to(root).as_posix(),sha256=sha(f),bytes=f.stat().st_size,native_graph=proof)
if mode=="fresh":assert row==prior["asset"]
assert originals()[0]==before
receipt=dict(status="AUTHORED_PENDING_FRESH_NATIVE" if mode=="author" else "FRESH_NATIVE_HUMID_FLOOR_GRAPH_PASS_PENDING_RENDER",asset=row,texture_count=18,actual_unchanged_nonrock_texture_objects=15,actual_replaced_rock_objects=3,old_materials_unchanged=True,native_compile_errors=[],release_eligible=False,publication_authority=False,actual_visual_relief=False)
if mode=="fresh":receipt["author_sha256"]=sha(folder/"author.json")
with out.open("x",encoding="utf8") as f:json.dump(receipt,f,indent=2)
u.log("STUDIO_HUMID_FLOOR_GRAPH "+receipt["status"])
