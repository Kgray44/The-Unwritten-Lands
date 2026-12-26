"""Root-only separate wave-action seam derivative author/fresh qualification.
No native launch, asset copy, runtime mutation or owner activation by this source.
"""
from pathlib import Path
import hashlib,json,os,sys,traceback
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root==Path(os.environ["STUDIO_WATER_WAVE_ACTION_SEAM_PRIVATE_PROJECT"]).resolve()
assert root.name=="Project" and root.parent.name=="StudioWaterWaveActionSeamAuthor"
tools=Path(os.environ["STUDIO_WATER_WAVE_ACTION_SEAM_SOURCE_TOOLS"]).resolve();assert tools.drive.upper()=="D:"
sys.path.insert(0,str(tools))
from StudioInlandWaterV3 import original_normalize,ORIGINAL_PACKAGE,ORIGINAL_ASSET_SHA
from StudioInlandWaterWaveAction import V6_PACKAGE,V6_ASSET_SHA
from StudioInlandWaterWaveActionSeam import ACTION_PACKAGE,ACTION_ASSET_SHA,ACTION_CODE_SHA,DERIVATIVE_PACKAGE,patch
MEL=u.MaterialEditingLibrary;lib=u.EditorAssetLibrary;prop=u.MaterialProperty
out=root/"Saved/StudioWaterWaveActionSeam"
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def file(package):return root/'Content'/(package.removeprefix('/Game/')+'.uasset')
def semantic(g):return {k:v for k,v in g.items()if k!="raw_expression_names"}
def preserved():
    assert sha(file(ORIGINAL_PACKAGE))==ORIGINAL_ASSET_SHA and sha(file(V6_PACKAGE))==V6_ASSET_SHA and sha(file(ACTION_PACKAGE))==ACTION_ASSET_SHA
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


def verify_source():
    preserved()
    old=Path(os.environ["STUDIO_WATER_WAVE_ACTION_SEAM_PRIOR_FRESH"]).resolve()
    assert old.drive.upper()=="D:" and sha(old)=="ff155de2b0dc76c0cf8cc8a6fb99448d5014a60d267095a915be25062c580483"
    prior=json.loads(old.read_bytes());assert prior["status"]=="FRESH_GRAPH_VERIFIED_PENDING_NATIVE_RENDER" and prior["new_asset_sha256"]==ACTION_ASSET_SHA
    src=lib.load_asset(ACTION_PACKAGE);assert isinstance(src,u.Material)
    g=graph(src);assert g["source_code_sha256"]==ACTION_CODE_SHA and semantic(g)==semantic(prior["new_graph"])
    return src,g
def qualify(src,g,dst):
    q=graph(dst)
    expected=hashlib.sha256(patch(source_code(src)[1]).encode()).hexdigest()
    assert q["source_code_sha256"]==expected
    assert {k:v for k,v in semantic(q).items()if k!="source_code_sha256"}=={k:v for k,v in semantic(g).items()if k!="source_code_sha256"}
    return q
def write(name,data):
    out.mkdir(parents=True,exist_ok=True)
    with (out/(name+".json")).open("x",encoding="utf8")as f:json.dump(data,f,indent=2)
def author():
    assert not file(DERIVATIVE_PACKAGE).exists() and not lib.does_asset_exist(DERIVATIVE_PACKAGE)
    src,g=verify_source();name=DERIVATIVE_PACKAGE.rsplit("/",1)[1];path=DERIVATIVE_PACKAGE.rsplit("/",1)[0]
    dst=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,path,src);assert isinstance(dst,u.Material) and dst!=src
    node,_=source_code(dst);node.set_editor_property("code",patch(source_code(src)[1]));assert not MEL.recompile_material(dst)
    q=qualify(src,g,dst);assert lib.save_loaded_asset(dst,False);preserved()
    write("author",dict(status="AUTHORED_PENDING_FRESH",source_action_asset_sha256=ACTION_ASSET_SHA,new_asset_sha256=sha(file(DERIVATIVE_PACKAGE)),old_graph=g,new_graph=q,actual_gpu_pixels=False,release_eligible=False))
    u.log("STUDIO_WAVE_ACTION_SEAM_AUTHOR COMPLETE action_original_unchanged=1 only_surface_code_changed=1 actual_gpu_pixels=0")
def fresh():
    old=out/"author.json";prior=json.loads(old.read_bytes());assert prior["status"]=="AUTHORED_PENDING_FRESH" and sha(file(DERIVATIVE_PACKAGE))==prior["new_asset_sha256"]
    src,g=verify_source();dst=lib.load_asset(DERIVATIVE_PACKAGE);assert isinstance(dst,u.Material) and not MEL.recompile_material(dst)
    q=qualify(src,g,dst);assert semantic(g)==semantic(prior["old_graph"]) and semantic(q)==semantic(prior["new_graph"])
    preserved();assert sha(file(DERIVATIVE_PACKAGE))==prior["new_asset_sha256"]
    write("fresh",dict(status="FRESH_SEAM_GRAPH_VERIFIED_PENDING_NATIVE_RENDER",author_sha256=sha(old),source_action_asset_sha256=ACTION_ASSET_SHA,new_asset_sha256=sha(file(DERIVATIVE_PACKAGE)),new_graph=q,actual_gpu_pixels=False,release_eligible=False))
    u.log("STUDIO_WAVE_ACTION_SEAM_FRESH COMPLETE graph_verified=1 actual_gpu_pixels=0")
flags=set(u.SystemLibrary.get_command_line().split())
assert {"-unattended","-RenderOffscreen"}<=flags
assert ("-StudioWaterWaveActionSeamAuthor"in flags)!=("-StudioWaterWaveActionSeamFresh"in flags)
try:author() if "-StudioWaterWaveActionSeamAuthor"in flags else fresh()
except Exception:u.log_error(traceback.format_exc());raise
