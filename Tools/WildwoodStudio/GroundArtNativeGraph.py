"""Native graph creation/readback only; no runtime or release approval."""
from pathlib import Path
import json,sys
from GroundArtSource import *
from TextureSourceHeader import registry_dimensions
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Verdant/Lantern"))
from LivingGroundWind import WIND
def build(u,lib,tools,assets,root,aid,mpc,living,stem):
    folder=NATIVE_ROOT+"/"+aid
    m=tools.create_asset("M_"+aid,folder+"/Materials",u.Material,u.MaterialFactoryNew());assert isinstance(m,u.Material)
    m.set_editor_property("two_sided",True)
    m.set_editor_property("blend_mode",u.BlendMode.BLEND_OPAQUE)
    m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE if living else u.MaterialShadingModel.MSM_DEFAULT_LIT)
    p=u.MaterialProperty;s=u.MaterialSamplerType
    def node(typ,**props):
        n=lib.create_material_expression(m,typ);assert n
        for k,v in props.items():n.set_editor_property(k,v)
        return n
    def prop(n,out,k):assert lib.connect_material_property(n,out,k),k
    def link(a,out,b,pin):assert lib.connect_material_expressions(a,out,b,pin),pin
    d=node(u.MaterialExpressionTextureSample,texture=assets["T_Diffuse"],sampler_type=s.SAMPLERTYPE_COLOR)
    n=node(u.MaterialExpressionTextureSample,texture=assets["T_Normal"],sampler_type=s.SAMPLERTYPE_NORMAL)
    arm=node(u.MaterialExpressionTextureSample,texture=assets["T_ARM"],sampler_type=s.SAMPLERTYPE_MASKS)
    prop(d,"RGB",p.MP_BASE_COLOR);prop(n,"RGB",p.MP_NORMAL);prop(arm,"R",p.MP_AMBIENT_OCCLUSION);prop(arm,"G",p.MP_ROUGHNESS)
    prop(node(u.MaterialExpressionConstant,r=0.),"",p.MP_METALLIC)
    # Provider glTF metallicFactor zero, no alpha data in any JPEG or mesh.
    assert not lib.get_material_property_input_node(m,p.MP_OPACITY_MASK)
    if living:
        gain=node(u.MaterialExpressionConstant,r=.65);trans=node(u.MaterialExpressionMultiply)
        link(d,"RGB",trans,"A");link(gain,"",trans,"B");prop(trans,"",p.MP_SUBSURFACE_COLOR)
        def cp(key,index):return node(u.MaterialExpressionScalarParameter,parameter_name=key,default_value=0.,use_custom_primitive_data=True,primitive_data_index=index)
        pins=[("LocalCm",node(u.MaterialExpressionLocalPosition),"XYZ"),("RootZ",cp("LivingGroundRootZ",20),""),("PlantHeight",cp("LivingGroundHeight",21),""),("RootX",cp("LivingGroundRootX",22),""),("RootY",cp("LivingGroundRootY",23),""),("Clock",node(u.MaterialExpressionTime),""),("StemKind",node(u.MaterialExpressionConstant,r=stem),""),("WindVelocity",node(u.MaterialExpressionCollectionParameter,collection=mpc,parameter_name="WindVelocity"),"")]
        wind=node(u.MaterialExpressionCustom,code=WIND,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        assert len(lib.get_material_expression_input_names(wind))<=1
        wind.set_editor_property("inputs",[]);assert not list(lib.get_material_expression_input_names(wind))
        for index,(key,expr,out) in enumerate(pins):
            assert lib.add_custom_input(wind,key)==index;link(expr,out,wind,key)
        assert list(lib.get_material_expression_input_names(wind))==[x[0] for x in pins]
        prop(wind,"",p.MP_WORLD_POSITION_OFFSET);m.set_editor_property("max_world_position_offset_displacement",45.)
    usage=u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
    if not lib.has_material_usage(m,usage):lib.set_base_material_usage(m,usage,True)
    assert lib.has_material_usage(m,usage)
    errors=list(lib.recompile_material(m));assert not errors,errors
    assert u.EditorAssetLibrary.save_loaded_asset(m,False)
    return m
def verify(u,lib,root,aid,mpc,mat,living,stem):
    folder=NATIVE_ROOT+"/"+aid
    assert isinstance(mat,u.Material) and mat.get_path_name()==folder+"/Materials/M_"+aid+".M_"+aid
    assert mat.get_editor_property("two_sided") and mat.get_editor_property("blend_mode")==u.BlendMode.BLEND_OPAQUE
    assert mat.get_editor_property("shading_model")== (u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE if living else u.MaterialShadingModel.MSM_DEFAULT_LIT)
    assert lib.has_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    p=u.MaterialProperty;c=u.TextureCompressionSettings;s=u.MaterialSamplerType
    reg=u.AssetRegistryHelpers.get_asset_registry();reg.scan_paths_synchronous([folder+"/Textures"],True)
    check={}
    for prop,pin,name,srgb,comp,sample in ((p.MP_BASE_COLOR,"RGB","T_Diffuse",True,c.TC_DEFAULT,s.SAMPLERTYPE_COLOR),(p.MP_NORMAL,"RGB","T_Normal",False,c.TC_NORMALMAP,s.SAMPLERTYPE_NORMAL),(p.MP_AMBIENT_OCCLUSION,"R","T_ARM",False,c.TC_MASKS,s.SAMPLERTYPE_MASKS),(p.MP_ROUGHNESS,"G","T_ARM",False,c.TC_MASKS,s.SAMPLERTYPE_MASKS)):
        node=lib.get_material_property_input_node(mat,prop);assert isinstance(node,u.MaterialExpressionTextureSample)
        assert str(lib.get_material_property_input_node_output_name(mat,prop)).upper()==pin
        tex=node.get_editor_property("texture");assert isinstance(tex,u.Texture2D) and tex.get_path_name()==folder+"/Textures/"+name+"."+name
        path=texture_path(root,aid,name);assert Path(tex.get_editor_property("asset_import_data").get_first_filename()).resolve()==path
        assert registry_dimensions(u.EditorAssetLibrary.get_tag_values(tex.get_path_name()))==image_dimensions(path)==[2048,2048]
        assert tex.get_editor_property("srgb")==srgb and tex.get_editor_property("compression_settings")==comp and node.get_editor_property("sampler_type")==sample
        if name=="T_Normal":assert tex.get_editor_property("flip_green_channel")
        check[name]={"native":tex.get_path_name(),"source_sha256":sha(path),"source_dims":[2048,2048]}
    metallic=lib.get_material_property_input_node(mat,p.MP_METALLIC);assert isinstance(metallic,u.MaterialExpressionConstant) and metallic.get_editor_property("r")==0.
    assert not lib.get_material_property_input_node(mat,p.MP_OPACITY_MASK)
    motion=lib.get_material_property_input_node(mat,p.MP_WORLD_POSITION_OFFSET)
    if living:
        assert isinstance(motion,u.MaterialExpressionCustom) and motion.get_editor_property("code").replace("\r","")==WIND
        assert list(lib.get_material_expression_input_names(motion))==["LocalCm","RootZ","PlantHeight","RootX","RootY","Clock","StemKind","WindVelocity"]
        inp=list(lib.get_inputs_for_material_expression(mat,motion))
        names=list(lib.get_material_expression_input_names(motion))
        assert len(names)==len(inp)==8 and all(inp)
        wired=dict(zip(names,inp))
        assert isinstance(wired["LocalCm"],u.MaterialExpressionLocalPosition) and isinstance(wired["Clock"],u.MaterialExpressionTime)
        assert [str(wired[k].get_editor_property("parameter_name")) for k in ("RootZ","PlantHeight","RootX","RootY")]==["LivingGroundRootZ","LivingGroundHeight","LivingGroundRootX","LivingGroundRootY"]
        assert isinstance(wired["StemKind"],u.MaterialExpressionConstant) and wired["StemKind"].get_editor_property("r")==stem
        assert isinstance(wired["WindVelocity"],u.MaterialExpressionCollectionParameter)
        params={str(x.get_editor_property("parameter_name")):x for x in inp if isinstance(x,u.MaterialExpressionScalarParameter)}
        for name,i in (("LivingGroundRootZ",20),("LivingGroundHeight",21),("LivingGroundRootX",22),("LivingGroundRootY",23)):
            assert params[name].get_editor_property("use_custom_primitive_data") and params[name].get_editor_property("primitive_data_index")==i
        cols=[x for x in inp if isinstance(x,u.MaterialExpressionCollectionParameter)]
        assert len(cols)==1 and cols[0].get_editor_property("collection")==mpc and str(cols[0].get_editor_property("parameter_name"))=="WindVelocity"
        constants=[x for x in inp if isinstance(x,u.MaterialExpressionConstant)];assert len(constants)==1 and constants[0].get_editor_property("r")==stem
        assert lib.get_material_property_input_node(mat,p.MP_SUBSURFACE_COLOR)
        assert abs(mat.get_editor_property("max_world_position_offset_displacement")-45.)<.01
    else:assert not motion
    return {"material":mat.get_path_name(),"textures":check,"opaque_geometry":True,"rooted_WPO_graph_verified":living,"actual_rendered_motion":"NOT_RUN"}
