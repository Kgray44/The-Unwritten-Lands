"""Private, exact parent-derived habitat/surface-film author and independent fresh verification."""
import hashlib,json,os,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioGroundInputs import verify_stage,sha
from StudioDuffTileableRockMaterial import HLSL as OLD_HLSL,PARAMS as OLD_PARAMS,ROCK_BINDINGS,TILE_METRES
from StudioDuffHabitatOpticsMaterial import HLSL,PARAMS

ROOT=Path(r"D:\UnwrittenLands")
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==ROOT/"WildwoodStudioDuffHabitatOpticsAuthor"
mode=os.environ.get("STUDIO_DUFF_HABITAT_OPTICS_MODE");assert mode in ("author","fresh")
outdir=root/"Saved/StudioDuffHabitatOptics";out=outdir/(mode+".json");assert not out.exists()
lib=u.MaterialEditingLibrary;ea=u.EditorAssetLibrary;props=u.MaterialProperty
# Root supplies an exact prior native fresh receipt and its reviewed SHA.
# No guessed package hashes or implicit stage fallback.
parent_receipt=Path(os.environ["STUDIO_DUFF_TILEABLE_FRESH_RECEIPT"]).resolve()
parent_sha=os.environ["STUDIO_DUFF_TILEABLE_FRESH_SHA256"]
assert len(parent_sha)==64 and sha(parent_receipt)==parent_sha
parent=json.loads(parent_receipt.read_text(encoding="utf8"))
assert parent["status"]=="FRESH_NATIVE_DUFF_TILEABLE_ROCK_GRAPH_PASS_PENDING_RENDER" and parent["old_materials_unchanged"] and not parent["release_eligible"]
OLD={}
for row in parent["assets"]:
    variant=row["variant"];assert variant in ("Duff","PhotoUV") and variant not in OLD
    exact={"Duff":"Content/Foundry/StudioTerrain/DuffTileableRock/M_WildwoodStudioGroundDuffTileableRock.uasset","PhotoUV":"Content/Foundry/StudioTerrain/DuffTileableRock/M_WildwoodStudioGroundPhotoReliefUVTileableRock.uasset"}
    assert row["package"]==exact[variant] and len(row["sha256"])==64
    OLD[variant]=("/Game/"+row["package"].removeprefix("Content/").removesuffix(".uasset"),row["sha256"])
assert set(OLD)=={"Duff","PhotoUV"}
NEW={"Duff":"/Game/Foundry/StudioTerrain/DuffHabitatOptics/M_WildwoodStudioDuffHabitatOptics","PhotoUV":"/Game/Foundry/StudioTerrain/DuffHabitatOptics/M_WildwoodStudioPhotoUVHabitatOptics"}
ROCK_SHA={"RockBase":"ac09c39fccd9deaf7c65c9a3a33db2e091a4f573906ef1c766926a4199b76d41","RockNormal":"1a160881eea4994896ed333edaeba476a828715d614bb03d88b05e0d9c896444","RockORH":"511ca960ddc166fc61ea641b9eb202cd11c91a711653d0afd5e2cfb355f0a8ac"}
PLAN_SHA="827bc3236c62044ac9f159d1a3b48f55fc62b7e345826dbd3879ae93a4cccb3c"
def physical(p):return root/("Content/"+p.removeprefix("/Game/")+".uasset")
def links(master,node):
    names=[str(x) for x in lib.get_material_expression_input_names(node)]
    nodes=list(lib.get_inputs_for_material_expression(master,node))
    outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(node)]
    assert len(names)==len(nodes)==len(outputs)
    return {k:(v,p) for k,v,p in zip(names,nodes,outputs)}
def validate(master,variant,textures,code):
    params=OLD_PARAMS if code==OLD_HLSL else PARAMS
    assert isinstance(master,u.Material)
    assert master.get_editor_property("blend_mode")==u.BlendMode.BLEND_OPAQUE
    assert master.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_DEFAULT_LIT
    assert master.get_editor_property("tangent_space_normal") and not master.get_editor_property("two_sided")
    custom=lib.get_material_property_input_node(master,props.MP_BASE_COLOR)
    assert isinstance(custom,u.MaterialExpressionCustom) and custom.get_editor_property("code")==code
    assert all(lib.get_material_property_input_node(master,p)==custom for p in (props.MP_NORMAL,props.MP_ROUGHNESS,props.MP_AMBIENT_OCCLUSION))
    assert not any(lib.get_material_property_input_node(master,p) for p in (props.MP_WORLD_POSITION_OFFSET,props.MP_PIXEL_DEPTH_OFFSET,props.MP_EMISSIVE_COLOR))
    wire=links(master,custom);expected={"UV0","Moisture","Canopy","Rock","Exposure",*params,*textures}
    assert set(wire)==expected and len(wire)==len(expected)
    pins={"Moisture":"R","Canopy":"G","Rock":"B","Exposure":"A"}
    for name,(node,pin) in wire.items():
        assert node is not None
        if name in textures:
            assert isinstance(node,u.MaterialExpressionTextureObjectParameter) and node.get_editor_property("texture")==textures[name]
            assert str(node.get_editor_property("parameter_name"))==name
        elif name in params:
            assert isinstance(node,u.MaterialExpressionScalarParameter) and str(node.get_editor_property("parameter_name"))==name and abs(node.get_editor_property("default_value")-params[name])<1e-5
        elif name in pins:
            assert isinstance(node,u.MaterialExpressionVertexColor) and pin==pins[name]
        elif variant=="Duff":
            assert isinstance(node,u.MaterialExpressionTextureCoordinate) and node.get_editor_property("coordinate_index")==0
        else:
            assert isinstance(node,u.MaterialExpressionAdd)
            pair=links(master,node);assert set(pair)=={"A","B"}
            uv,mask=pair["A"][0],pair["B"][0]
            assert isinstance(uv,u.MaterialExpressionTextureCoordinate) and uv.get_editor_property("coordinate_index")==0
            assert isinstance(mask,u.MaterialExpressionComponentMask) and mask.get_editor_property("r") and mask.get_editor_property("g") and not mask.get_editor_property("b") and not mask.get_editor_property("a")
            inner=links(master,mask);assert len(inner)==1;vector=next(iter(inner.values()))[0]
            assert isinstance(vector,u.MaterialExpressionVectorParameter) and str(vector.get_editor_property("parameter_name"))=="ReliefUVOrigin"
            val=vector.get_editor_property("default_value");assert all(abs(getattr(val,k))<1e-7 for k in ("r","g","b","a"))
    return custom,wire,dict(custom_wires=len(wire),texture_count=len(textures),nonrock_texture_count=12,rock_texture_count=3,scalar_count=len(params),
        input_uv="UV0" if variant=="Duff" else "UV0 + ReliefUVOrigin.RG",
        hlsl_sha256=hashlib.sha256(code.encode()).hexdigest())
def originals():
    stage=verify_stage(root);assert stage["plan_sha256"]==PLAN_SHA
    for path,pin in OLD.values():assert sha(physical(path))==pin
    for n,path in ROCK_BINDINGS.items():assert sha(physical(path))==ROCK_SHA[n]
    source={n:u.load_asset(path) for n,path in stage["texture_bindings"].items()}
    rock={n:u.load_asset(path) for n,path in ROCK_BINDINGS.items()}
    assert all(isinstance(v,u.Texture2D) for v in source.values()) and all(isinstance(v,u.Texture2D) for v in rock.values())
    assert len(source)==15 and len(rock)==3
    for name,tex in rock.items():
        # Exact prior e1505 native success: registry imported dimensions,
        # not cold commandlet platform/LOD effective dimensions.
        tags={str(k):str(v) for k,v in ea.get_tag_values(ROCK_BINDINGS[name]).items()}
        imported=tags.get("Dimensions","")
        platform=[tex.blueprint_get_size_x(),tex.blueprint_get_size_y()]
        u.log(f"STUDIO_DUFF_HABITAT_ROCK_TEXTURE {name} imported={imported} platform={platform} registry_format={tags.get('Format','')}")
        assert imported=="2048x2048",(name,imported,platform)
        assert tex.get_path_name()==ROCK_BINDINGS[name]+"."+ROCK_BINDINGS[name].rsplit("/",1)[-1]
        assert tex.get_editor_property("srgb")==name.endswith("Base")
        assert tex.get_editor_property("address_x")==tex.get_editor_property("address_y")==u.TextureAddress.TA_WRAP
        if name.endswith("Normal"):assert tex.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_NORMALMAP
        elif name.endswith("ORH"):assert tex.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_MASKS
    for variant,(path,pin) in OLD.items():validate(u.load_asset(path),variant,{**source,**rock},OLD_HLSL)
    return stage,source,rock
stage,source,rock=originals();expected={**source,**rock}
assert sum(expected[k]!=source[k] for k in source)==3
if mode=="author":
    assert not outdir.exists() and not any(ea.does_asset_exist(v) for v in NEW.values());outdir.mkdir()
    folder=NEW["Duff"].rsplit("/",1)[0];assert ea.make_directory(folder) or ea.does_directory_exist(folder)
else:
    prior=json.loads((outdir/"author.json").read_text());assert prior["status"]=="AUTHORED_PENDING_FRESH_NATIVE"
files=[]
for variant,dest in NEW.items():
    if mode=="author":
        master=ea.duplicate_asset(OLD[variant][0],dest)
        custom,wire,_=validate(master,variant,expected,OLD_HLSL)
        film=lib.create_material_expression(master,u.MaterialExpressionScalarParameter,980,780)
        film.set_editor_property("parameter_name","GroundWetness");film.set_editor_property("default_value",0.)
        lib.add_custom_input(custom,"GroundWetness");assert lib.connect_material_expressions(film,"",custom,"GroundWetness")
        custom.set_editor_property("code",HLSL)
    else:
        old=next(r for r in prior["assets"] if r["variant"]==variant);assert sha(physical(dest))==old["sha256"]
        master=u.load_asset(dest)
    _,_,proof=validate(master,variant,expected,HLSL)
    errors=list(lib.recompile_material(master));assert not errors,errors
    if mode=="author":assert ea.save_loaded_asset(master,False)
    f=physical(dest);row=dict(variant=variant,package=f.relative_to(root).as_posix(),bytes=f.stat().st_size,sha256=sha(f),native_graph=proof)
    if mode=="fresh":assert row==old
    files.append(row)
assert originals()[0]==stage and sha(parent_receipt)==parent_sha
receipt=dict(status="AUTHORED_PENDING_FRESH_NATIVE" if mode=="author" else "FRESH_NATIVE_DUFF_HABITAT_OPTICS_GRAPH_PASS_PENDING_RENDER",assets=files,
  source_plan_sha256=PLAN_SHA,old_materials_unchanged=True,prior_fresh_sha256=parent_sha,rock_scale_m=TILE_METRES["Rock"],tileable_source="Poly Haven mossy_rock CC0",
  original_pbr_texture_count=15,actual_replaced_rock_objects=0,actual_nonrock_objects_unchanged=12,actual_all_texture_objects_unchanged=15,live_owner_parameter="GroundWetness",live_owner_runtime_verified=False,native_compile_errors=[],release_eligible=False,publication_authority=False)
if mode=="fresh":receipt["author_sha256"]=sha(outdir/"author.json")
with out.open("x",encoding="utf8") as f:json.dump(receipt,f,indent=2)
u.log("STUDIO_DUFF_HABITAT_OPTICS_GRAPH "+receipt["status"])
