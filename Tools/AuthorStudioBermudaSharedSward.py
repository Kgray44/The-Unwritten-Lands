"""Run only in an explicitly admitted separate UE editor source stage.
Duplicate one private material; original meshes, WPO and source textures untouched."""
from pathlib import Path
import hashlib,json,os,sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioBermudaSharedSeatAtlas import HLSL
ORIGINAL="/Game/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/M_BermudaMediumSwardRootWind"
DERIV="/Game/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/M_BermudaSharedSeatAtlas"
OLD_WPO_SHA="60a5b0ee8fdf79baeeedb51c9c4bdde6cc57bf3c107c73949860e4d1fe320ec1"
ADD="return Wind + float3(0,0,Seat.x);"
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def req(ok,msg):
    if not ok:raise RuntimeError(msg)
def main():
    import unreal as u
    p=u.MaterialProperty;lib=u.MaterialEditingLibrary
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    cfgpath=Path(os.environ["STUDIO_SHARED_SWARD_PLAN"]);cfg=json.loads(cfgpath.read_bytes())
    req(sha(cfgpath)==os.environ["STUDIO_SHARED_SWARD_PLAN_SHA"] and root==Path(cfg["stage"]).resolve() and root.name=="Project" and root.parent.name=="StudioSharedSwardAuthor01","exact isolated stage")
    req(not Path(r"D:\UnwrittenLands\gaming-mode.gate").exists(),"gaming gate")
    prior=Path(cfg["prior"]);req(sha(prior)==cfg["prior_sha256"],"exact actual medium fresh receipt")
    old=json.loads(prior.read_bytes())
    def original_files():
        for row in cfg["files"]:
            f=root/row["package"];req(f.is_file() and f.stat().st_size==row["bytes"] and sha(f)==row["sha256"],"original file changed: "+str(f))
    original_files()
    def incoming(n,mat):
        names=list(lib.get_material_expression_input_names(n));nodes=list(lib.get_inputs_for_material_expression(mat,n));outs=list(lib.get_input_node_output_names_for_material_expression(n))
        req(len(names)==len(nodes)==len(outs),"actual named pin arrays")
        return {str(key):(src,str(out)) for key,src,out in zip(names,nodes,outs) if src is not None}
    def original_info(n,mat,seen=frozenset()):
        req(n is not None and n.get_path_name() not in seen,"no original graph cycles")
        seen=seen|{n.get_path_name()};r={"class":n.get_class().get_name()}
        if isinstance(n,u.MaterialExpressionTextureSample):
            tex=n.get_editor_property("texture");req(isinstance(tex,u.Texture2D),"authentic texture")
            r.update(texture=tex.get_path_name(),sampler=str(n.get_editor_property("sampler_type")),srgb=tex.get_editor_property("srgb"),compression=str(tex.get_editor_property("compression_settings")),flip_green=tex.get_editor_property("flip_green_channel"))
        elif isinstance(n,u.MaterialExpressionConstant):r["value"]=float(n.get_editor_property("r"))
        else:req(isinstance(n,u.MaterialExpressionMultiply),"original graph node class")
        r["inputs"]={k:{"out":out,"source":original_info(src,mat,seen)} for k,(src,out) in incoming(n,mat).items()}
        return r
    props=(p.MP_BASE_COLOR,p.MP_NORMAL,p.MP_AMBIENT_OCCLUSION,p.MP_ROUGHNESS,p.MP_METALLIC,p.MP_OPACITY_MASK,p.MP_SUBSURFACE_COLOR)
    def source_properties(mat):
        return {str(prop):{"output":str(lib.get_material_property_input_node_output_name(mat,prop)),"node":original_info(lib.get_material_property_input_node(mat,prop),mat)} for prop in props}
    def wind(n,mat):
        req(isinstance(n,u.MaterialExpressionCustom) and hashlib.sha256(n.get_editor_property("code").replace("\r","").encode()).hexdigest()==OLD_WPO_SHA,"actual exact old wind code")
        pins=incoming(n,mat);req(list(pins)==["RootUV1","RootUV2","Clock","WindVelocity"],"unchanged wind pins")
        a,b,c,d=[v[0] for v in pins.values()]
        req(all(isinstance(x,u.MaterialExpressionTextureCoordinate) and x.get_editor_property("coordinate_index")==i for x,i in ((a,1),(b,2))) and isinstance(c,u.MaterialExpressionTime) and isinstance(d,u.MaterialExpressionCollectionParameter) and str(d.get_editor_property("parameter_name"))=="WindVelocity" and d.get_editor_property("collection").get_path_name()=="/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind","actual owner same")
        return b
    original=u.load_asset(ORIGINAL);req(original and source_properties(original)==old["actual_graph"]["surface"],"original graph exactly same as real fresh receipt")
    wind(lib.get_material_property_input_node(original,p.MP_WORLD_POSITION_OFFSET),original)
    phase=os.environ["STUDIO_SHARED_SWARD_PHASE"];author=root/"Saved/SharedSwardAuthor.json";fresh=root/"Saved/SharedSwardFresh.json"
    req(not fresh.exists(),"new independent fresh output only")
    def node(mat,typ,**props):
        n=lib.create_material_expression(mat,typ);req(n,"actual native node")
        for k,v in props.items():n.set_editor_property(k,v)
        return n
    def connect(src,out,dst,pin):req(lib.connect_material_expressions(src,out,dst,pin),"native wire "+pin)
    def custom(mat,code,kind,inputs):
        n=node(mat,u.MaterialExpressionCustom,code=code,output_type=kind);n.set_editor_property("inputs",[])
        for i,(name,src,out) in enumerate(inputs):
            req(lib.add_custom_input(n,name)==i,"custom pin index");connect(src,out,n,name)
        return n
    if phase=="author":
        req(not author.exists() and not u.EditorAssetLibrary.does_asset_exist(DERIV),"new duplicate only")
        mat=u.EditorAssetLibrary.duplicate_asset(ORIGINAL,DERIV);req(isinstance(mat,u.Material),"new material")
        oldwind=lib.get_material_property_input_node(mat,p.MP_WORLD_POSITION_OFFSET);uv2=wind(oldwind,mat)
        originalmask=lib.get_material_property_input_node(mat,p.MP_OPACITY_MASK);originalout=str(lib.get_material_property_input_node_output_name(mat,p.MP_OPACITY_MASK))
        ordinal=node(mat,u.MaterialExpressionComponentMask,r=False,g=True,b=False,a=False);connect(uv2,"",ordinal,"Input")
        row=node(mat,u.MaterialExpressionPerInstanceCustomData,data_index=0,const_default_value=0.)
        generation=node(mat,u.MaterialExpressionPerInstanceCustomData,data_index=1,const_default_value=0.)
        arm=lib.get_material_property_input_node(mat,p.MP_ROUGHNESS).get_editor_property("texture")
        tex=node(mat,u.MaterialExpressionTextureObjectParameter,parameter_name="StudioRootSeatAtlas",texture=arm,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        decode=custom(mat,HLSL,u.CustomMaterialOutputType.CMOT_FLOAT2,[("RootOrdinalUV",ordinal,""),("Row",row,""),("Generation",generation,""),("SeatAtlas",tex,"")])
        add=custom(mat,ADD,u.CustomMaterialOutputType.CMOT_FLOAT3,[("Wind",oldwind,""),("Seat",decode,"")])
        interp=node(mat,u.MaterialExpressionVertexInterpolator);connect(decode,"",interp,"VS")
        valid=node(mat,u.MaterialExpressionComponentMask,r=False,g=True,b=False,a=False);connect(interp,"PS",valid,"Input")
        mask=node(mat,u.MaterialExpressionMultiply);connect(originalmask,originalout,mask,"A");connect(valid,"",mask,"B")
        req(lib.connect_material_property(add,"",p.MP_WORLD_POSITION_OFFSET) and lib.connect_material_property(mask,"",p.MP_OPACITY_MASK),"actual derivative output wiring")
        mat.set_editor_property("max_world_position_offset_displacement",42.)
    elif phase=="fresh":
        req(author.is_file(),"independent existing authored material");mat=u.load_asset(DERIV)
    else:raise RuntimeError("invalid phase")
    req(mat and mat.get_path_name()==DERIV+"."+DERIV.rsplit("/",1)[1],"exact new material")
    req(mat.get_editor_property("two_sided") and mat.get_editor_property("blend_mode")==u.BlendMode.BLEND_MASKED and mat.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE and abs(mat.get_editor_property("opacity_mask_clip_value")-.333)<1e-5 and mat.get_editor_property("max_world_position_offset_displacement")==42. and lib.has_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES),"original PBR/blend and bounded WPO")
    for prop in props:
        if prop==p.MP_OPACITY_MASK:continue
        req({"output":str(lib.get_material_property_input_node_output_name(mat,prop)),"node":original_info(lib.get_material_property_input_node(mat,prop),mat)}==old["actual_graph"]["surface"][str(prop)],"original untouched surface "+str(prop))
    add=lib.get_material_property_input_node(mat,p.MP_WORLD_POSITION_OFFSET);req(isinstance(add,u.MaterialExpressionCustom) and add.get_editor_property("code")==ADD,"actual final WPO additive")
    addpins=incoming(add,mat);req(list(addpins)==["Wind","Seat"],"exact final WPO inputs")
    uv2=wind(addpins["Wind"][0],mat);decode=addpins["Seat"][0];req(isinstance(decode,u.MaterialExpressionCustom) and decode.get_editor_property("code").replace("\r","")==HLSL,"exact actual point load")
    pins=incoming(decode,mat);req(list(pins)==["RootOrdinalUV","Row","Generation","SeatAtlas"],"all actual atlas input pins")
    for index,key in enumerate(("Row","Generation")):
        inst=pins[key][0];req(isinstance(inst,u.MaterialExpressionPerInstanceCustomData) and inst.get_editor_property("data_index")==index and inst.get_editor_property("const_default_value")==0.,"exact per-instance index")
    def green_mask(n,source):
        req(isinstance(n,u.MaterialExpressionComponentMask) and not n.get_editor_property("r") and n.get_editor_property("g") and not n.get_editor_property("b") and not n.get_editor_property("a") and list(incoming(n,mat).values())[0][0]==source,"actual green channel")
    green_mask(pins["RootOrdinalUV"][0],uv2)
    tex=pins["SeatAtlas"][0];req(isinstance(tex,u.MaterialExpressionTextureObjectParameter) and str(tex.get_editor_property("parameter_name"))=="StudioRootSeatAtlas" and tex.get_editor_property("texture").get_path_name()==old["actual_graph"]["surface"][str(p.MP_ROUGHNESS)]["node"]["texture"],"exact atlas parameter placeholder")
    mask=lib.get_material_property_input_node(mat,p.MP_OPACITY_MASK);req(isinstance(mask,u.MaterialExpressionMultiply),"preserved opacity times mask")
    maskpins=incoming(mask,mat);req(set(maskpins)=={"A","B"},"two opacity pins")
    originalalpha,out=maskpins["A"];req({"output":out,"node":original_info(originalalpha,mat)}==old["actual_graph"]["surface"][str(p.MP_OPACITY_MASK)],"actual source alpha exact")
    valid=maskpins["B"][0];ip=list(incoming(valid,mat).values())[0][0];green_mask(valid,ip)
    req(isinstance(ip,u.MaterialExpressionVertexInterpolator) and list(incoming(ip,mat))==["VS"] and incoming(ip,mat)["VS"][0]==decode,"actual VS readback to opacity")
    graph={"original_wpo_sha256":OLD_WPO_SHA,"decode_sha256":hashlib.sha256(HLSL.encode()).hexdigest(),"original_alpha_unchanged":True,"original_pbr_unchanged":True,"actual_instance_indices":[0,1],"actual_vertex_interpolator_vs":True,"ordinal_denominator":4096,"max_wpo_cm":42,"original_material":ORIGINAL,"derivative":DERIV,"gpu_or_optical":"NOT_RUN"}
    f=root/"Content/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/M_BermudaSharedSeatAtlas.uasset"
    if phase=="author":
        errors=list(lib.recompile_material(mat));req(not errors,"actual graph compile errors "+str(errors))
        req(u.EditorAssetLibrary.save_loaded_asset(mat,False),"save exact new private material")
        author.write_text(json.dumps({"status":"AUTHORED_PENDING_INDEPENDENT_FRESH","graph":graph,"sha256":sha(f)},indent=2))
    else:
        a=json.loads(author.read_bytes());req(a["graph"]==graph and a["sha256"]==sha(f),"exact fresh reopened graph/bytes")
        fresh.write_text(json.dumps({"status":"FRESH_GRAPH_VERIFIED_PENDING_GPU_AND_OPTICAL","graph":graph,"sha256":sha(f),"author_sha256":sha(author),"release_eligible":False},indent=2))
    original_files();u.log("STUDIO_SHARED_SWARD_MATERIAL "+phase+" COMPLETE")
if __name__=="__main__":main()
