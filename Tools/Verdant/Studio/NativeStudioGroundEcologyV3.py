"""Private V3 author and independent read-only fresh check; no asset replacement."""
import hashlib,json,os,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioGroundInputs import verify_stage,sha
from StudioGroundEcologyV3 import HLSL,PARAMS,TILE_METRES
V2AUTHOR="7ac5ed92f02709c01fdaaf685deb68ae6e538cdd74cde87c13c2bd06d38ceefa"
V2FRESH="3cd0efd9b17e31a98423234c57e33123f3541a0032f9ab6b86591cfea850c7e3"
NATIVE="/Game/Foundry/StudioTerrain/EcologyV3"
MASTER=NATIVE+"/M_WildwoodStudioGroundEcologyV3"
INSTANCES={"MI_WildwoodStudioGroundEcologyV3":0.,"MI_WildwoodStudioGroundEcologyV3WeightsA":1.,"MI_WildwoodStudioGroundEcologyV3WeightsB":2.}
def load(p):return json.loads(p.read_text(encoding="utf-8-sig"))
def existing(root):
    inputs=verify_stage(root);folder=root/"Saved/StudioGroundSource"
    va=folder/"ecology-v2-author.json";vf=folder/"ecology-v2-fresh.json"
    assert sha(va)==V2AUTHOR and sha(vf)==V2FRESH
    old=load(folder/"author.json");v2=load(va);fresh=load(vf)
    assert fresh["status"]=="FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER" and fresh["texture_count"]==18 and fresh["author_sha256"]==V2AUTHOR
    for row in [*old["files"],*v2["files"]]:
        p=root/row["package"];assert sha(p)==row["sha256"] and p.stat().st_size==row["bytes"]
    assert v2["texture_count"]==18
    return inputs,v2["texture_bindings"]
def texture_checks(u,bindings):
    out={}
    for name,path in bindings.items():
        t=u.load_asset(path);assert isinstance(t,u.Texture2D)
        assert t.get_editor_property("srgb")==name.endswith("Base")
        if name.endswith("Normal"):assert t.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_NORMALMAP
        elif name.endswith("ORH"):assert t.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_MASKS
        assert t.get_editor_property("address_x")==u.TextureAddress.TA_WRAP and t.get_editor_property("address_y")==u.TextureAddress.TA_WRAP
        if name=="GreenMossNormal":assert not t.get_editor_property("flip_green_channel")
        out[name]=t
    assert len(out)==18
    return out
def main():
    import unreal as u
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    assert root.parent==Path(r"D:\UnwrittenLands") and root.name.startswith("WildwoodStudioGroundEcologyV3Author-") and os.environ["UNWRITTEN_STUDIO_GROUND_V3_AUTHOR"]=="1"
    mode=os.environ["UNWRITTEN_STUDIO_GROUND_V3_MODE"];assert mode in ("author","fresh")
    before,bindings=existing(root);tex=texture_checks(u,bindings)
    folder=root/"Saved/StudioGroundSource";author=folder/"ecology-v3-author.json";fresh=folder/"ecology-v3-fresh.json";assert not fresh.exists()
    ea=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools();lib=u.MaterialEditingLibrary;p=u.MaterialProperty
    outdir=root/"Content/Foundry/StudioTerrain/EcologyV3"
    if mode=="author":
        assert not outdir.exists() and not author.exists()
        assert ea.make_directory(NATIVE) or ea.does_directory_exist(NATIVE)
        master=tools.create_asset(MASTER.rsplit("/",1)[-1],NATIVE,u.Material,u.MaterialFactoryNew());assert isinstance(master,u.Material)
        for k,v in dict(material_domain=u.MaterialDomain.MD_SURFACE,blend_mode=u.BlendMode.BLEND_OPAQUE,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,two_sided=False,tangent_space_normal=True).items():master.set_editor_property(k,v)
        def node(cls,**props):
            x=lib.create_material_expression(master,cls);assert x
            for k,v in props.items():x.set_editor_property(k,v)
            return x
        custom=node(u.MaterialExpressionCustom,code=HLSL,description="V1 exact litter with selective genuine moss; private weight debug",output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        assert len(lib.get_material_expression_input_names(custom))<=1
        custom.set_editor_property("inputs",[]);assert not list(lib.get_material_expression_input_names(custom))
        def link(x,out,name):
            i=len(lib.get_material_expression_input_names(custom));assert lib.add_custom_input(custom,name)==i
            assert lib.connect_material_expressions(x,out,custom,name),name
        uv=node(u.MaterialExpressionTextureCoordinate,coordinate_index=0);vertex=node(u.MaterialExpressionVertexColor)
        link(uv,"","UV0")
        for name,pin in (("Moisture","R"),("Canopy","G"),("Rock","B"),("Exposure","A")):link(vertex,pin,name)
        for k,v in PARAMS.items():link(node(u.MaterialExpressionScalarParameter,parameter_name=k,default_value=v),"",k)
        for name,t in tex.items():
            s=u.MaterialSamplerType.SAMPLERTYPE_COLOR if name.endswith("Base") else u.MaterialSamplerType.SAMPLERTYPE_NORMAL if name.endswith("Normal") else u.MaterialSamplerType.SAMPLERTYPE_MASKS
            link(node(u.MaterialExpressionTextureObjectParameter,parameter_name=name,texture=t,sampler_type=s),"",name)
        for name,typ,property in (("SurfaceNormal",u.CustomMaterialOutputType.CMOT_FLOAT3,p.MP_NORMAL),("SurfaceRough",u.CustomMaterialOutputType.CMOT_FLOAT1,p.MP_ROUGHNESS),("SurfaceAO",u.CustomMaterialOutputType.CMOT_FLOAT1,p.MP_AMBIENT_OCCLUSION)):
            lib.add_custom_output(custom,name,typ);assert lib.connect_material_property(custom,name,property)
        assert lib.connect_material_property(custom,"",p.MP_BASE_COLOR)
        for prop,value in ((p.MP_METALLIC,0.),(p.MP_SPECULAR,.5)):assert lib.connect_material_property(node(u.MaterialExpressionConstant,r=value),"",prop)
        pins=list(lib.get_material_expression_input_names(custom));expected={"UV0","Moisture","Canopy","Rock","Exposure",*PARAMS,*tex}
        assert len(pins)==len(expected)==29 and set(pins)==expected,pins
        lib.layout_material_expressions(master);errors=list(lib.recompile_material(master));assert not errors,errors
        assert ea.save_loaded_asset(master,False)
        for name,debug in INSTANCES.items():
            mi=tools.create_asset(name,NATIVE,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew());assert isinstance(mi,u.MaterialInstanceConstant)
            lib.set_material_instance_parent(mi,master)
            if debug:assert lib.set_material_instance_scalar_parameter_value(mi,"StudioWeightDebug",debug)
            lib.update_material_instance(mi)
            assert mi.get_editor_property("parent")==master and ea.save_loaded_asset(mi,False)
        files=[{"package":f.relative_to(root).as_posix(),"sha256":sha(f),"bytes":f.stat().st_size} for f in sorted(outdir.iterdir()) if f.is_file()]
        assert len(files)==4 and all(x["package"].endswith(".uasset") for x in files)
        assert existing(root)==(before,bindings)
        with author.open("x",encoding="utf8") as f:json.dump({"status":"AUTHORED_PENDING_FRESH","source_v2_author_sha256":V2AUTHOR,"source_v2_fresh_sha256":V2FRESH,"shader_sha256":hashlib.sha256(HLSL.encode()).hexdigest(),"texture_bindings":bindings,"parameters":PARAMS,"instances":INSTANCES,"files":files,"native_compile_errors":errors,"publication_authority":False},f,indent=2)
        u.log("STUDIO_GROUND_V3_AUTHOR COMPLETE packages=4 textures=18")
    else:
        a=load(author);assert a["status"]=="AUTHORED_PENDING_FRESH" and a["texture_bindings"]==bindings and not a["native_compile_errors"]
        assert a["shader_sha256"]==hashlib.sha256(HLSL.encode()).hexdigest()
        for row in a["files"]:assert sha(root/row["package"])==row["sha256"] and (root/row["package"]).stat().st_size==row["bytes"]
        master=u.load_asset(MASTER);assert isinstance(master,u.Material)
        assert master.get_editor_property("blend_mode")==u.BlendMode.BLEND_OPAQUE and master.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_DEFAULT_LIT
        custom=lib.get_material_property_input_node(master,p.MP_BASE_COLOR);assert isinstance(custom,u.MaterialExpressionCustom) and custom.get_editor_property("code").replace("\r","")==HLSL
        assert all(lib.get_material_property_input_node(master,q)==custom for q in (p.MP_NORMAL,p.MP_ROUGHNESS,p.MP_AMBIENT_OCCLUSION))
        assert not any(lib.get_material_property_input_node(master,q) for q in (p.MP_WORLD_POSITION_OFFSET,p.MP_PIXEL_DEPTH_OFFSET,p.MP_EMISSIVE_COLOR))
        pins=list(lib.get_material_expression_input_names(custom));expected={"UV0","Moisture","Canopy","Rock","Exposure",*PARAMS,*tex};assert len(pins)==len(expected)==29 and set(pins)==expected
        for name,debug in INSTANCES.items():
            mi=u.load_asset(NATIVE+"/"+name);assert isinstance(mi,u.MaterialInstanceConstant) and mi.get_editor_property("parent")==master
            for k,v in PARAMS.items():assert abs(lib.get_material_instance_scalar_parameter_value(mi,k)-(debug if k=="StudioWeightDebug" else v))<1e-5
            for k,t in tex.items():assert lib.get_material_instance_texture_parameter_value(mi,k)==t
        errors=list(lib.recompile_material(master));assert not errors,errors
        assert existing(root)==(before,bindings)
        for row in a["files"]:assert sha(root/row["package"])==row["sha256"]
        with fresh.open("x",encoding="utf8") as f:json.dump({"status":"FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER","author_sha256":sha(author),"texture_count":18,"shader_sha256":a["shader_sha256"],"debug_basecolor_weight_groups":[["Soil","MossLitter","Leaf"],["Needle","Rock","GreenMoss"]],"native_compile_errors":errors,"publication_authority":False,"release_eligible":False},f,indent=2)
        u.log("STUDIO_GROUND_V3_FRESH VERIFIED packages=4 textures=18")
if __name__=="__main__":main()
