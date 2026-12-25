"""Owner-specific isolated native author/fresh graph for photo relief UV rebase.
Existing original Duff material and all 15 photographic textures immutable.
Native launch and private stage copy are separate root-reviewed operations.
"""
import hashlib,json,os,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioGroundInputs import verify_stage,sha
from StudioDuffBedsMaterial import HLSL,PARAMS
from StudioDuffBedsGraph import verify_wires

ROOT=Path(r"D:\UnwrittenLands")
OLD="/Game/Foundry/StudioTerrain/DuffBeds/M_WildwoodStudioGroundDuffBeds"
OLD_MI="/Game/Foundry/StudioTerrain/DuffBeds/MI_WildwoodStudioGroundDuffBeds"
NEW="/Game/Foundry/StudioTerrain/PhotoReliefUV/M_WildwoodStudioGroundPhotoReliefUV"
OLD_SHA="90d79fb1a77d548c6adaf37c27b1487e95c9103239bcf252e03643d83698c021"
MI_SHA="31f6fae9217be4f9580014768d3f02a4eedd7a7898025637b64bfa215d27cb7c"
PLAN_SHA="827bc3236c62044ac9f159d1a3b48f55fc62b7e345826dbd3879ae93a4cccb3c"

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==ROOT/"WildwoodStudioPhotoReliefUVAuthor" and root.parent==ROOT
mode=os.environ.get("STUDIO_PHOTO_RELIEF_UV_MODE")
assert mode in ("author","fresh")
evidence=root/"Saved/StudioPhotoReliefUV"
out=evidence/(mode+".json")
assert not out.exists()
lib=u.MaterialEditingLibrary;ea=u.EditorAssetLibrary;props=u.MaterialProperty
def physical(name): return root/("Content/"+name.removeprefix("/Game/")+".uasset")
def check_originals():
    before=verify_stage(root)
    assert before["plan_sha256"]==PLAN_SHA
    assert sha(physical(OLD))==OLD_SHA and sha(physical(OLD_MI))==MI_SHA
    base=u.load_asset(OLD);mi=u.load_asset(OLD_MI)
    assert isinstance(base,u.Material) and isinstance(mi,u.MaterialInstanceConstant) and mi.get_editor_property("parent")==base
    custom=lib.get_material_property_input_node(base,props.MP_BASE_COLOR)
    assert isinstance(custom,u.MaterialExpressionCustom) and custom.get_editor_property("code")==HLSL
    actual={name:u.load_asset(path) for name,path in before["texture_bindings"].items()}
    assert len(actual)==15 and all(isinstance(x,u.Texture2D) for x in actual.values())
    original_wires=verify_wires(u,lib,base,custom,PARAMS,actual)
    for name,tex in actual.items():assert lib.get_material_instance_texture_parameter_value(mi,name)==tex
    for name,value in PARAMS.items():assert abs(lib.get_material_instance_scalar_parameter_value(mi,name)-value)<1e-5
    return before,actual,original_wires

def input_links(master,node):
    names=[str(x) for x in lib.get_material_expression_input_names(node)]
    nodes=list(lib.get_inputs_for_material_expression(master,node))
    outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(node)]
    assert len(names)==len(nodes)==len(outputs)
    return {k:(v,pin) for k,v,pin in zip(names,nodes,outputs)}

def verify(master,actual,original_wires):
    assert isinstance(master,u.Material)
    assert master.get_editor_property("blend_mode")==u.BlendMode.BLEND_OPAQUE
    assert master.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_DEFAULT_LIT
    assert master.get_editor_property("tangent_space_normal") and not master.get_editor_property("two_sided")
    custom=lib.get_material_property_input_node(master,props.MP_BASE_COLOR)
    assert isinstance(custom,u.MaterialExpressionCustom) and custom.get_editor_property("code")==HLSL
    assert all(lib.get_material_property_input_node(master,x)==custom for x in (props.MP_NORMAL,props.MP_ROUGHNESS,props.MP_AMBIENT_OCCLUSION))
    assert not any(lib.get_material_property_input_node(master,x) for x in (props.MP_WORLD_POSITION_OFFSET,props.MP_PIXEL_DEPTH_OFFSET,props.MP_EMISSIVE_COLOR))
    links=input_links(master,custom)
    assert set(links)==set(original_wires) and len(links)==24
    for name,(node,pin) in links.items():
        assert node is not None
        if name=="UV0":continue
        assert node.get_class().get_name()==original_wires[name]["node"] and pin==original_wires[name]["output"]
        if name in actual:
            assert node.get_editor_property("texture")==actual[name] and str(node.get_editor_property("parameter_name"))==name
        elif name in PARAMS:
            assert str(node.get_editor_property("parameter_name"))==name and abs(node.get_editor_property("default_value")-PARAMS[name])<1e-5
    add,add_output=links["UV0"];assert isinstance(add,u.MaterialExpressionAdd)
    linked=input_links(master,add)
    assert set(linked)=={"A","B"}
    uv,uv_pin=linked["A"];mask,mask_pin=linked["B"]
    assert isinstance(uv,u.MaterialExpressionTextureCoordinate) and uv.get_editor_property("coordinate_index")==0
    assert isinstance(mask,u.MaterialExpressionComponentMask) and mask.get_editor_property("r") and mask.get_editor_property("g") and not mask.get_editor_property("b") and not mask.get_editor_property("a")
    mask_inputs=input_links(master,mask);assert len(mask_inputs)==1
    vector,_=next(iter(mask_inputs.values()))
    assert isinstance(vector,u.MaterialExpressionVectorParameter) and str(vector.get_editor_property("parameter_name"))=="ReliefUVOrigin"
    zero=vector.get_editor_property("default_value")
    assert all(abs(getattr(zero,k))<1e-7 for k in ("r","g","b","a"))
    return dict(custom_wires=24,unchanged_named_wires=23,uv_input="UV0 + ReliefUVOrigin.RG",
                original_texture_count=15,original_scalar_count=4,original_hlsl_sha256=hashlib.sha256(HLSL.encode()).hexdigest())

before,actual,old_wires=check_originals()
if mode=="author":
    assert not evidence.exists() and not ea.does_asset_exist(NEW)
    evidence.mkdir()
    assert ea.make_directory(NEW.rsplit("/",1)[0]) or ea.does_directory_exist(NEW.rsplit("/",1)[0])
    master=ea.duplicate_asset(OLD,NEW)
    assert isinstance(master,u.Material)
    custom=lib.get_material_property_input_node(master,props.MP_BASE_COLOR)
    uv,_=input_links(master,custom)["UV0"]
    vector=lib.create_material_expression(master,u.MaterialExpressionVectorParameter,-700,0)
    vector.set_editor_property("parameter_name","ReliefUVOrigin")
    vector.set_editor_property("default_value",u.LinearColor(0,0,0,0))
    mask=lib.create_material_expression(master,u.MaterialExpressionComponentMask,-500,0)
    for k,v in (("r",True),("g",True),("b",False),("a",False)):mask.set_editor_property(k,v)
    add=lib.create_material_expression(master,u.MaterialExpressionAdd,-300,0)
    assert lib.connect_material_expressions(vector,"",mask,"")
    assert lib.connect_material_expressions(uv,"",add,"A")
    assert lib.connect_material_expressions(mask,"",add,"B")
    assert lib.connect_material_expressions(add,"",custom,"UV0")
    proof=verify(master,actual,old_wires)
    errors=list(lib.recompile_material(master));assert not errors,errors
    assert ea.save_loaded_asset(master,False)
    status="AUTHORED_PENDING_FRESH_NATIVE"
else:
    author=evidence/"author.json"
    a=json.loads(author.read_text())
    assert a["status"]=="AUTHORED_PENDING_FRESH_NATIVE" and sha(physical(NEW))==a["asset"]["sha256"]
    master=u.load_asset(NEW)
    proof=verify(master,actual,old_wires);assert proof==a["native_graph"]
    errors=list(lib.recompile_material(master));assert not errors,errors
    # Do not save in fresh process.
    assert sha(physical(NEW))==a["asset"]["sha256"]
    status="FRESH_NATIVE_PHOTOGRAPHIC_RELIEF_UV_GRAPH_PASS_PENDING_RENDER"
assert check_originals()[0]==before
path=physical(NEW)
receipt=dict(status=status,mode=mode,original_master_sha256=OLD_SHA,original_mi_sha256=MI_SHA,source_plan_sha256=PLAN_SHA,
    original_inputs_unchanged=True,asset={"package":path.relative_to(root).as_posix(),"bytes":path.stat().st_size,"sha256":sha(path)},
    native_graph=proof,texture_bindings=before["texture_bindings"],native_compile_errors=errors,release_eligible=False,publication_authority=False)
with out.open("x",encoding="utf8") as stream:json.dump(receipt,stream,indent=2)
u.log("STUDIO_PHOTOGRAPHIC_RELIEF_UV_GRAPH "+status)
