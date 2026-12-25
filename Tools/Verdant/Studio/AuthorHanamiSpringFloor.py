"""Explicit private Ground037 spring-floor author / fresh native verification.
The isolated stage and source closure must be admitted by owner before launch.
No edits to original runtime, reference or prior donor stage.
"""
from pathlib import Path
import hashlib,json,os,sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioGroundInputs import sha
from NativeStudioGroundEcologyV3 import existing,texture_checks
from StudioDuffTileableRockMaterial import ROCK_BINDINGS
from StudioHanamiSpringFloorMaterial import HLSL,PARAMS
R=Path(r"D:\UnwrittenLands");root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==R/"WildwoodStudioHanamiSpringFloorAuthor01"
mode=os.environ["STUDIO_HANAMI_SPRING_AUTHOR_MODE"];assert mode in ("author","fresh")
cache=R/"StudioGroundCC0-20261224";source=cache/"provenance.json";plan=json.loads(source.read_bytes())
assert sha(source)=="75fca9fabc1d8703c3a5729d32bb2f5a90ffc96b35a02e6c9d15e980651e6740"
assert plan["asset"]=="Ground037" and plan["source_metres"]==2.1 and plan["license"]=="CC0-1.0"
assert sha(cache/"Ground037-provider.json")==plan["provider_metadata_sha256"]=="4ca0865b4fc809cd21dd0218496042556bd4b9d38f86a3dc74968c3a7fb378c7"
assert sha(cache/"Ground037_2K-PNG.zip")==plan["archive_sha256"]=="d36d714948dcb1eb075785f207132b333d8b4a508f539e20d981d53946c4dfed"
for row in [*plan["raw"].values(),plan["packed_orh"]]:
    f=cache/row["file"];assert sha(f)==row["sha256"] and f.stat().st_size==row["bytes"]
assert plan["raw"]["Color"]["sha256"]=="d8422045bc369dc1f113bfe3ee9a91faebeb65f074259770bc9bfd96357bfa85"
assert plan["raw"]["NormalDX"]["sha256"]=="4172ef58bc67d389bc89d38d7457f8c5d1c298ffde3414e5719cec1fcd6f064c"
assert plan["packed_orh"]["sha256"]=="b3076e78e8fefe426c08ab68d7ccbc04c24f00f9f6c9ee29925a297b861de83a"
# Prior real PBR material inputs from the exact existing source stage, not newly guessed maps.
before,bindings=existing(root);bindings={**bindings,**ROCK_BINDINGS};tex=texture_checks(u,bindings)
old=root/"Content/Foundry/StudioTerrain/HumidForestFloor/M_WildwoodStudioHumidForestFloor.uasset"
assert sha(old)=="1649da36e54e086ff98cd9f6188315a9838fafa25faec5c3d5a067e07248652e"
for n,p in ROCK_BINDINGS.items():
    expected={"RockBase":"ac09c39fccd9deaf7c65c9a3a33db2e091a4f573906ef1c766926a4199b76d41","RockNormal":"1a160881eea4994896ed333edaeba476a828715d614bb03d88b05e0d9c896444","RockORH":"511ca960ddc166fc61ea641b9eb202cd11c91a711653d0afd5e2cfb355f0a8ac"}[n]
    assert sha(root/("Content/"+p.removeprefix("/Game/")+".uasset"))==expected
folder="/Game/Foundry/StudioTerrain/HanamiSpringFloor";master_path=folder+"/M_HanamiSpringFloor"
outdir=root/"Content/Foundry/StudioTerrain/HanamiSpringFloor";evidence=root/"Saved/StudioHanamiSpringFloor";out=evidence/(mode+".json")
assert not out.exists()
ea=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools();lib=u.MaterialEditingLibrary;P=u.MaterialProperty
old_packages={p.relative_to(root).as_posix():sha(p) for p in (root/"Content").rglob("*.uasset") if not p.is_relative_to(outdir)}
if mode=="author":assert not outdir.exists() and not evidence.exists();evidence.mkdir(parents=True)
else:
    prior=json.loads((evidence/"author.json").read_bytes());assert prior["status"]=="AUTHORED_PENDING_FRESH_SPRING_FLOOR" and prior["original_packages"]==old_packages
for param,src,name in (("SpringCoverBase",plan["raw"]["Color"],"T_Ground037Base"),("SpringCoverNormal",plan["raw"]["NormalDX"],"T_Ground037Normal"),("SpringCoverORH",plan["packed_orh"],"T_Ground037ORH")):
    path=folder+"/"+name
    if mode=="author":
        assert not ea.does_asset_exist(path)
        task=u.AssetImportTask()
        for k,v in dict(filename=str(cache/src["file"]),destination_path=folder,destination_name=name,automated=True,replace_existing=False,save=False).items():task.set_editor_property(k,v)
        tools.import_asset_tasks([task])
    t=u.load_asset(path);assert isinstance(t,u.Texture2D) and t.get_path_name()==path+"."+name
    compression=u.TextureCompressionSettings.TC_DEFAULT if param.endswith("Base") else u.TextureCompressionSettings.TC_NORMALMAP if param.endswith("Normal") else u.TextureCompressionSettings.TC_MASKS
    if mode=="author":
        t.set_editor_property("srgb",param.endswith("Base"));t.set_editor_property("compression_settings",compression)
        t.set_editor_property("address_x",u.TextureAddress.TA_WRAP);t.set_editor_property("address_y",u.TextureAddress.TA_WRAP)
        if param.endswith("Normal"):t.set_editor_property("flip_green_channel",False)
        assert ea.save_loaded_asset(t,False)
    assert t.get_editor_property("srgb")==param.endswith("Base") and t.get_editor_property("compression_settings")==compression
    assert t.get_editor_property("address_x")==t.get_editor_property("address_y")==u.TextureAddress.TA_WRAP
    if param.endswith("Normal"):assert not t.get_editor_property("flip_green_channel")
    tags={str(k):str(v) for k,v in ea.get_tag_values(path).items()};assert tags.get("Dimensions")=="2048x2048",(name,tags)
    tex[param]=t
assert len(tex)==21
if mode=="author":
    master=tools.create_asset("M_HanamiSpringFloor",folder,u.Material,u.MaterialFactoryNew());assert isinstance(master,u.Material)
    for k,v in dict(material_domain=u.MaterialDomain.MD_SURFACE,blend_mode=u.BlendMode.BLEND_OPAQUE,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,two_sided=False,tangent_space_normal=True).items():master.set_editor_property(k,v)
    def node(cls,**props):
        x=lib.create_material_expression(master,cls);assert x
        for k,v in props.items():x.set_editor_property(k,v)
        return x
    custom=node(u.MaterialExpressionCustom,code=HLSL,description="Hanami spring overgrown earth actual Ground037; physical data not tint",output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("inputs",[]);assert not list(lib.get_material_expression_input_names(custom))
    def link(x,out,name):
        i=len(lib.get_material_expression_input_names(custom));assert lib.add_custom_input(custom,name)==i
        assert lib.connect_material_expressions(x,out,custom,name)
    link(node(u.MaterialExpressionTextureCoordinate,coordinate_index=0),"","UV0");vc=node(u.MaterialExpressionVertexColor)
    for n,p in (("Moisture","R"),("Canopy","G"),("Rock","B"),("Exposure","A")):link(vc,p,n)
    for n,v in PARAMS.items():link(node(u.MaterialExpressionScalarParameter,parameter_name=n,default_value=v),"",n)
    for n,t in tex.items():
        samp=u.MaterialSamplerType.SAMPLERTYPE_COLOR if n.endswith("Base") else u.MaterialSamplerType.SAMPLERTYPE_NORMAL if n.endswith("Normal") else u.MaterialSamplerType.SAMPLERTYPE_MASKS
        link(node(u.MaterialExpressionTextureObjectParameter,parameter_name=n,texture=t,sampler_type=samp),"",n)
    for n,typ,prop in (("SurfaceNormal",u.CustomMaterialOutputType.CMOT_FLOAT3,P.MP_NORMAL),("SurfaceRough",u.CustomMaterialOutputType.CMOT_FLOAT1,P.MP_ROUGHNESS),("SurfaceAO",u.CustomMaterialOutputType.CMOT_FLOAT1,P.MP_AMBIENT_OCCLUSION)):
        lib.add_custom_output(custom,n,typ);assert lib.connect_material_property(custom,n,prop)
    assert lib.connect_material_property(custom,"",P.MP_BASE_COLOR)
    for prop,v in ((P.MP_METALLIC,0.),(P.MP_SPECULAR,.5)):assert lib.connect_material_property(node(u.MaterialExpressionConstant,r=v),"",prop)
    lib.layout_material_expressions(master)
else:master=u.load_asset(master_path)
assert isinstance(master,u.Material) and master.get_editor_property("blend_mode")==u.BlendMode.BLEND_OPAQUE and master.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_DEFAULT_LIT and master.get_editor_property("tangent_space_normal") and not master.get_editor_property("two_sided")
custom=lib.get_material_property_input_node(master,P.MP_BASE_COLOR)
assert isinstance(custom,u.MaterialExpressionCustom) and custom.get_editor_property("code").replace("\r","")==HLSL
assert all(lib.get_material_property_input_node(master,q)==custom for q in (P.MP_NORMAL,P.MP_ROUGHNESS,P.MP_AMBIENT_OCCLUSION))
assert not any(lib.get_material_property_input_node(master,q) for q in (P.MP_WORLD_POSITION_OFFSET,P.MP_PIXEL_DEPTH_OFFSET,P.MP_EMISSIVE_COLOR))
names=[str(x) for x in lib.get_material_expression_input_names(custom)];nodes=list(lib.get_inputs_for_material_expression(master,custom));outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(custom)]
assert len(names)==len(nodes)==len(outputs)==33 and set(names)=={"UV0","Moisture","Canopy","Rock","Exposure",*PARAMS,*tex}
for n,x,q in zip(names,nodes,outputs):
    if n in tex:assert isinstance(x,u.MaterialExpressionTextureObjectParameter) and str(x.get_editor_property("parameter_name"))==n and x.get_editor_property("texture")==tex[n]
    elif n in PARAMS:assert isinstance(x,u.MaterialExpressionScalarParameter) and str(x.get_editor_property("parameter_name"))==n and abs(x.get_editor_property("default_value")-PARAMS[n])<1e-5
    elif n=="UV0":assert isinstance(x,u.MaterialExpressionTextureCoordinate) and x.get_editor_property("coordinate_index")==0
    else:assert isinstance(x,u.MaterialExpressionVertexColor) and q=={"Moisture":"R","Canopy":"G","Rock":"B","Exposure":"A"}[n]
errors=list(lib.recompile_material(master));assert not errors,errors
if mode=="author":assert ea.save_loaded_asset(master,False)
files={p.relative_to(root).as_posix():sha(p) for p in outdir.glob("*.uasset")}
assert len(files)==4 and old_packages=={p.relative_to(root).as_posix():sha(p) for p in (root/"Content").rglob("*.uasset") if not p.is_relative_to(outdir)}
if mode=="fresh":assert files==prior["files"] and prior["hlsl_sha256"]==hashlib.sha256(HLSL.encode()).hexdigest()
receipt=dict(status="AUTHORED_PENDING_FRESH_SPRING_FLOOR" if mode=="author" else "FRESH_NATIVE_HANAMI_SPRING_FLOOR_GRAPH_PASS_PENDING_RENDER",original_packages=old_packages,files=files,source_provenance_sha256=sha(source),hlsl_sha256=hashlib.sha256(HLSL.encode()).hexdigest(),texture_count=21,scalar_count=len(PARAMS),custom_wires=len(names),no_displacement=True,no_emissive=True,release_eligible=False,publication_authority=False)
if mode=="fresh":receipt["author_sha256"]=sha(evidence/"author.json")
with out.open("x",encoding="utf8") as f:json.dump(receipt,f,indent=2)
u.log("STUDIO_HANAMI_SPRING_FLOOR_GRAPH "+receipt["status"])
