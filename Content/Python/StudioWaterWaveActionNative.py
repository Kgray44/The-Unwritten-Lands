"""Private exact V6 duplicate with independently authored action atlas inputs.
Root only in fresh separately admitted isolated author project. No native launch
or asset copies are performed by this source-only branch.
"""
from pathlib import Path
import hashlib,json,os,sys,traceback
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root==Path(os.environ["STUDIO_WATER_WAVE_ACTION_PRIVATE_PROJECT"]).resolve()
assert root.name=="Project" and root.parent.name=="StudioWaterWaveActionAuthor"
source_tools=Path(os.environ["STUDIO_WATER_WAVE_ACTION_SOURCE_TOOLS"]).resolve();assert source_tools.drive.upper()=="D:"
sys.path.insert(0,str(source_tools))
from StudioInlandWaterV3 import original_normalize,ORIGINAL_PACKAGE,ORIGINAL_ASSET_SHA
from StudioInlandWaterWaveAction import V6_PACKAGE,V6_CODE_SHA,V6_ASSET_SHA,DERIVATIVE_PACKAGE,REQUIRED_INPUTS,patch
MEL=u.MaterialEditingLibrary;lib=u.EditorAssetLibrary;prop=u.MaterialProperty
out=root/"Saved/StudioWaterWaveAction"
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def file(package):return root/'Content'/(package.removeprefix('/Game/')+'.uasset')
def source_code(mat):
    node=MEL.get_material_property_input_node(mat,prop.MP_BASE_COLOR)
    assert isinstance(node,u.MaterialExpressionCustom)
    return node,original_normalize(node.get_editor_property('code'))
def graph(mat):
    assert mat.get_editor_property('shading_model')==u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER
    node,code=source_code(mat); assert not mat.get_editor_property('tangent_space_normal')
    exprs=list(MEL.get_material_expressions(mat))
    # Native UObject names are not serialization identities across duplication.
    # Exact ordered native expression array gives a one-to-one graph witness;
    # compare class, coordinates, every input and actual source output pin.
    def ordinal(e):
        if e is None:return None
        indices=[i for i,x in enumerate(exprs) if x==e]
        assert len(indices)==1,'Graph input is not a unique local expression'
        return indices[0]
    pins={}
    for key in (prop.MP_BASE_COLOR,prop.MP_NORMAL,prop.MP_ROUGHNESS,prop.MP_OPACITY,prop.MP_SPECULAR):
        v=MEL.get_material_property_input_node(mat,key);assert v==node
        pins[str(key)]=[ordinal(v),str(MEL.get_material_property_input_node_output_name(mat,key))]
    wpo=MEL.get_material_property_input_node(mat,prop.MP_WORLD_POSITION_OFFSET);assert isinstance(wpo,u.MaterialExpressionCustom)
    pins[str(prop.MP_WORLD_POSITION_OFFSET)]=[ordinal(wpo),str(MEL.get_material_property_input_node_output_name(mat,prop.MP_WORLD_POSITION_OFFSET))]
    vol=[e for e in exprs if isinstance(e,u.MaterialExpressionSingleLayerWaterMaterialOutput)];assert len(vol)==1
    def connections(e):
        names=MEL.get_material_expression_input_names(e);sources=MEL.get_inputs_for_material_expression(mat,e)
        outputs=MEL.get_input_node_output_names_for_material_expression(e)
        assert len(names)==len(sources)==len(outputs)
        return [[str(n),ordinal(src),str(o)] for n,src,o in zip(names,sources,outputs)]
    vi=MEL.get_inputs_for_material_expression(mat,vol[0]);assert len(vi)==4 and all(vi)
    defaults={}; rows=[]
    def properties(e,fields):
        return {k:e.get_editor_property(k) for k in fields}
    for i,e in enumerate(exprs):
        cls=e.get_class().get_name()
        attrs=properties(e,('material_expression_editor_x','material_expression_editor_y'))
        if isinstance(e,(u.MaterialExpressionScalarParameter,u.MaterialExpressionVectorParameter)):
            px=str(e.get_editor_property('parameter_name'));val=e.get_editor_property('default_value')
            value=[float(val.r),float(val.g),float(val.b),float(val.a)] if isinstance(e,u.MaterialExpressionVectorParameter) else float(val)
            defaults[str(i)+':'+px]=value
            attrs.update(parameter=px,default=value)
        elif isinstance(e,u.MaterialExpressionTextureObjectParameter):
            tex=e.get_editor_property('texture')
            attrs.update(parameter=str(e.get_editor_property('parameter_name')),texture=tex.get_path_name() if tex else None,sampler_type=str(e.get_editor_property('sampler_type')))
        elif isinstance(e,u.MaterialExpressionCustom):
            attrs.update(output_type=str(e.get_editor_property('output_type')),
                description=e.get_editor_property('description'),
                custom_inputs=[str(x.get_editor_property('input_name')) for x in e.get_editor_property('inputs')],
                custom_outputs=[[str(x.get_editor_property('output_name')),str(x.get_editor_property('output_type'))] for x in e.get_editor_property('additional_outputs')],
                defines=[[x.get_editor_property('define_name'),x.get_editor_property('define_value')] for x in e.get_editor_property('additional_defines')],
                includes=list(e.get_editor_property('include_file_paths')),preamble=e.get_editor_property('preamble'),
                non_surface_code=None if e==node else original_normalize(e.get_editor_property('code')))
        elif isinstance(e,u.MaterialExpressionTextureCoordinate):
            attrs.update(properties(e,('coordinate_index','u_tiling','v_tiling','un_mirror_u','un_mirror_v')))
        elif isinstance(e,u.MaterialExpressionTime):
            attrs.update(properties(e,('ignore_pause','override_period','period')))
        elif isinstance(e,u.MaterialExpressionWorldPosition):
            attrs['world_position_shader_offset']=str(e.get_editor_property('world_position_shader_offset'))
        else:
            assert isinstance(e,(u.MaterialExpressionVertexColor,u.MaterialExpressionVertexInterpolator,u.MaterialExpressionSingleLayerWaterMaterialOutput)),cls
        rows.append([i,cls,attrs,connections(e),list(MEL.get_material_expression_output_names(e))])
    return {'source_code_sha256':hashlib.sha256(code.encode()).hexdigest(),'shading_model':str(mat.get_editor_property('shading_model')),'blend_mode':str(mat.get_editor_property('blend_mode')),'two_sided':bool(mat.get_editor_property('two_sided')),'tangent_space_normal':bool(mat.get_editor_property('tangent_space_normal')),'slots':pins,'wpo_code':original_normalize(wpo.get_editor_property('code')),
            'volume_connections':connections(vol[0]),'parameter_defaults':defaults,'all_connection_rows':rows,
            'raw_expression_names':[e.get_name() for e in exprs]}



def preserved():
    assert sha(file(ORIGINAL_PACKAGE))==ORIGINAL_ASSET_SHA and sha(file(V6_PACKAGE))==V6_ASSET_SHA
def verify_source():
    preserved()
    src=lib.load_asset(V6_PACKAGE);assert isinstance(src,u.Material)
    g=graph(src);assert g["source_code_sha256"]==V6_CODE_SHA
    return src,g
def texture_inputs(mat):
    exprs=list(MEL.get_material_expressions(mat))
    found={}
    for expr in exprs:
        if isinstance(expr,u.MaterialExpressionTextureObjectParameter):
            found[str(expr.get_editor_property("parameter_name"))]=expr
    assert all(k in found for k in ("StudioLocalAirBefore","StudioLocalAirAfter"))
    return found
def qualify(src,g,dst):
    q=graph(dst);expected=patch(source_code(src)[1])
    assert source_code(dst)[1]==expected and q["source_code_sha256"]==hashlib.sha256(expected.encode()).hexdigest()
    for key in ("shading_model","blend_mode","two_sided","tangent_space_normal","slots","wpo_code","volume_connections"):
        assert q[key]==g[key],key
    old=g["all_connection_rows"];new=q["all_connection_rows"]
    assert len(new)==len(old)+5
    custom_index=g["slots"][str(prop.MP_BASE_COLOR)][0]
    for i,oldrow in enumerate(old):
        newrow=new[i]
        if i!=custom_index:
            assert oldrow==newrow,("unchanged original graph node",i)
            continue
        assert oldrow[:2]==newrow[:2] and oldrow[4]==newrow[4]
        attrs=dict(newrow[2]);inputs=attrs.pop("custom_inputs")
        oldattrs=dict(oldrow[2]);oldinputs=oldattrs.pop("custom_inputs")
        assert attrs==oldattrs and inputs==oldinputs+list(REQUIRED_INPUTS)
        assert newrow[3][:len(oldrow[3])]==oldrow[3]
        extra=newrow[3][len(oldrow[3]):]
        assert [x[0]for x in extra]==list(REQUIRED_INPUTS) and [x[1]for x in extra]==list(range(len(old),len(old)+5))
    defaults=q["parameter_defaults"]
    assert all(defaults[k]==v for k,v in g["parameter_defaults"].items())
    src_textures=texture_inputs(src);dst_textures=texture_inputs(dst)
    for i,key in enumerate(REQUIRED_INPUTS):
        row=new[len(old)+i];assert row[2]["parameter"]==key
        if i<2:
            assert row[1]=="MaterialExpressionTextureObjectParameter"
            base=src_textures[("StudioLocalAirBefore","StudioLocalAirAfter")[i]];actual=dst_textures[key]
            assert actual.get_editor_property("texture").get_path_name()==base.get_editor_property("texture").get_path_name()
            assert actual.get_editor_property("sampler_type")==base.get_editor_property("sampler_type")
        elif i<4:assert row[1]=="MaterialExpressionVectorParameter" and defaults[str(len(old)+i)+":"+key]==[0.,0.,0.,0.]
        else:assert row[1]=="MaterialExpressionScalarParameter" and defaults[str(len(old)+i)+":"+key]==0.
    return q
def write(name,data):
    out.mkdir(parents=True,exist_ok=True)
    with (out/(name+".json")).open("x",encoding="utf8")as f:json.dump(data,f,indent=2)
def author():
    assert not file(DERIVATIVE_PACKAGE).exists() and not lib.does_asset_exist(DERIVATIVE_PACKAGE)
    src,g=verify_source();name=DERIVATIVE_PACKAGE.rsplit("/",1)[1];path=DERIVATIVE_PACKAGE.rsplit("/",1)[0]
    dst=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,path,src);assert isinstance(dst,u.Material) and dst!=src
    node,_=source_code(dst);inputs=list(node.get_editor_property("inputs"))
    for key in REQUIRED_INPUTS:
        item=u.CustomInput();item.set_editor_property("input_name",key);inputs.append(item)
    node.set_editor_property("inputs",inputs)
    source_defaults=texture_inputs(src)
    for i,key in enumerate(REQUIRED_INPUTS):
        cls=u.MaterialExpressionTextureObjectParameter if i<2 else (u.MaterialExpressionVectorParameter if i<4 else u.MaterialExpressionScalarParameter)
        expr=MEL.create_material_expression(dst,cls,-1600,400+160*i);assert isinstance(expr,cls)
        expr.set_editor_property("parameter_name",key)
        if i<2:
            base=source_defaults[("StudioLocalAirBefore","StudioLocalAirAfter")[i]]
            expr.set_editor_property("texture",base.get_editor_property("texture"));expr.set_editor_property("sampler_type",base.get_editor_property("sampler_type"))
        elif i<4:expr.set_editor_property("default_value",u.LinearColor(0,0,0,0))
        else:expr.set_editor_property("default_value",0.)
        assert MEL.connect_material_expressions(expr,"RGBA" if i in (2,3) else "",node,key)
    node.set_editor_property("code",patch(source_code(src)[1]));assert not MEL.recompile_material(dst)
    q=qualify(src,g,dst);assert lib.save_loaded_asset(dst,False);preserved()
    write("author",dict(status="AUTHORED_PENDING_FRESH",source_v6_asset_sha256=V6_ASSET_SHA,new_asset_sha256=sha(file(DERIVATIVE_PACKAGE)),old_graph=g,new_graph=q,actual_gpu_pixels=False,release_eligible=False))
    u.log("STUDIO_WAVE_ACTION_GPU_AUTHOR COMPLETE original_v6_unchanged=1 default_disabled=1 actual_gpu_pixels=0")
def fresh():
    old=out/"author.json";prior=json.loads(old.read_bytes());assert prior["status"]=="AUTHORED_PENDING_FRESH" and sha(file(DERIVATIVE_PACKAGE))==prior["new_asset_sha256"]
    src,g=verify_source();dst=lib.load_asset(DERIVATIVE_PACKAGE);assert isinstance(dst,u.Material) and not MEL.recompile_material(dst)
    q=qualify(src,g,dst)
    # Serialized expression names may be regenerated; all semantic rows remain.
    for actual,previous in ((g,prior["old_graph"]),(q,prior["new_graph"])):
        assert {k:v for k,v in actual.items()if k!="raw_expression_names"}=={k:v for k,v in previous.items()if k!="raw_expression_names"}
    preserved();assert sha(file(DERIVATIVE_PACKAGE))==prior["new_asset_sha256"]
    write("fresh",dict(status="FRESH_GRAPH_VERIFIED_PENDING_NATIVE_RENDER",author_sha256=sha(old),source_v6_asset_sha256=V6_ASSET_SHA,new_asset_sha256=sha(file(DERIVATIVE_PACKAGE)),new_graph=q,actual_gpu_pixels=False,release_eligible=False))
    u.log("STUDIO_WAVE_ACTION_GPU_FRESH COMPLETE graph_verified=1 actual_gpu_pixels=0")
flags=set(u.SystemLibrary.get_command_line().split())
assert {"-unattended","-RenderOffscreen"}<=flags
assert ("-StudioWaterWaveActionAuthor"in flags)!=("-StudioWaterWaveActionFresh"in flags)
try:author() if "-StudioWaterWaveActionAuthor"in flags else fresh()
except Exception:u.log_error(traceback.format_exc());raise
