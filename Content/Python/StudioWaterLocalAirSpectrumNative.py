"""Guarded native author/fresh verification of one Studio-only water graph.
No original package alter, level save, game launch, or publication authority.
"""
from pathlib import Path
import hashlib,json,os,sys,traceback
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root==Path(os.environ['STUDIO_WATER_LOCAL_AIR_SPECTRUM_PRIVATE_PROJECT']).resolve()
sys.path.insert(0,str(root/'Tools'))
# Import exact selected source helper from the isolated source branch, not an arbitrary installed module.
source_tools=Path(os.environ['STUDIO_WATER_LOCAL_AIR_SPECTRUM_SOURCE_TOOLS']).resolve();assert source_tools.drive.upper()=='D:'
sys.path.insert(0,str(source_tools))
from StudioInlandWaterV3 import ORIGINAL_PACKAGE,ORIGINAL_ASSET_SHA,ORIGINAL_CODE_SHA,original_normalize,graph_differences,DERIVATIVE_PACKAGE as V3_PACKAGE
from StudioInlandWaterLocalAirSpectrum import DERIVATIVE_PACKAGE,patch,REQUIRED_CUSTOM_INPUTS
from StudioInlandWaterLocalAir import V3_SHA
V3_ASSET_SHA="84302cf95a5a826484ca078e086a465fd9e1e52c8264f9e71a743cb894332e11"
MEL=u.MaterialEditingLibrary; lib=u.EditorAssetLibrary; prop=u.MaterialProperty
out=root/'Saved/StudioWaterLocalAirSpectrum'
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

def verify_source():
    assert sha(file(ORIGINAL_PACKAGE))==ORIGINAL_ASSET_SHA and sha(file(V3_PACKAGE))==V3_ASSET_SHA
    original=lib.load_asset(ORIGINAL_PACKAGE);src=lib.load_asset(V3_PACKAGE)
    assert isinstance(original,u.Material) and isinstance(src,u.Material)
    assert graph(original)['source_code_sha256']==ORIGINAL_CODE_SHA
    g=graph(src);assert g['source_code_sha256']==V3_SHA
    return original,src,g

def write(name,payload):
    out.mkdir(parents=True,exist_ok=True);f=out/(name+'.json');assert not f.exists();f.write_text(json.dumps(payload,indent=2),encoding='utf-8')
def qualify(original,src,g,dst):
    old,c=source_code(original);expected=patch(c);n,h=source_code(dst);assert n!=old and h==expected
    observed=graph(dst)
    # Prove original material output, volume, WPO, exact ordered existing
    # expressions and their connections, except appended custom input wires.
    for key in ('shading_model','blend_mode','two_sided','tangent_space_normal','slots','wpo_code','volume_connections'):
        assert observed[key]==g[key],key
    oldrows=g['all_connection_rows'];rows=observed['all_connection_rows']
    assert len(rows)==len(oldrows)+5
    surface=g['slots'][str(prop.MP_BASE_COLOR)][0]
    for i,(a,b) in enumerate(zip(oldrows,rows)):
        if i!=surface:assert a==b,('preserved expression',i)
        else:
            assert a[0:2]==b[0:2] and a[4]==b[4] and a[3]==b[3][:len(a[3])]
            attrs=dict(b[2]);assert attrs.pop('custom_inputs')==a[2]['custom_inputs']+list(REQUIRED_CUSTOM_INPUTS)
            before=dict(a[2]);before.pop('custom_inputs');assert attrs==before
            assert [x[0] for x in b[3][len(a[3]):]]==list(REQUIRED_CUSTOM_INPUTS)
            assert [x[1] for x in b[3][len(a[3]):]]==list(range(len(oldrows),len(rows)))
            assert b[3][len(a[3])+2][2]=='RGBA'
    assert [row[2]['parameter'] for row in rows[len(oldrows):]]==list(REQUIRED_CUSTOM_INPUTS)
    assert observed['parameter_defaults'][str(len(oldrows)+4)+':StudioLocalAirValid']==0.
    assert all(observed['parameter_defaults'][key]==value for key,value in g['parameter_defaults'].items())
    return observed

def author():
    assert not file(DERIVATIVE_PACKAGE).exists() and not lib.does_asset_exist(DERIVATIVE_PACKAGE)
    original,src,g=verify_source();name=DERIVATIVE_PACKAGE.rsplit('/',1)[1];path=DERIVATIVE_PACKAGE.rsplit('/',1)[0]
    dst=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,path,src);assert isinstance(dst,u.Material) and dst!=src
    node,_=source_code(dst);inputs=list(node.get_editor_property('inputs'))
    default=lib.load_asset('/Engine/EngineResources/DefaultTexture');assert isinstance(default,u.Texture2D)
    for i,key in enumerate(REQUIRED_CUSTOM_INPUTS):
        item=u.CustomInput();item.set_editor_property('input_name',key);inputs.append(item)
    node.set_editor_property('inputs',inputs)
    for i,key in enumerate(REQUIRED_CUSTOM_INPUTS):
        cls=(u.MaterialExpressionTextureObjectParameter if i<2 else u.MaterialExpressionVectorParameter if i==2 else u.MaterialExpressionScalarParameter)
        expr=MEL.create_material_expression(dst,cls,-1100,300+160*i);assert isinstance(expr,cls)
        expr.set_editor_property('parameter_name',key)
        if i<2:
            expr.set_editor_property('texture',default)
            expr.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_COLOR if default.get_editor_property('srgb') else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        elif i==2:expr.set_editor_property('default_value',u.LinearColor(0,0,8,9))
        else:expr.set_editor_property('default_value',0.)
        assert MEL.connect_material_expressions(expr,'RGBA' if i==2 else '',node,key)
    node.set_editor_property('code',patch(source_code(original)[1]))
    assert not MEL.recompile_material(dst);q=qualify(original,src,g,dst)
    assert lib.save_loaded_asset(dst,False);assert sha(file(ORIGINAL_PACKAGE))==ORIGINAL_ASSET_SHA and sha(file(V3_PACKAGE))==V3_ASSET_SHA
    write('author',{'status':'AUTHORED_PENDING_FRESH','original_asset_sha256':ORIGINAL_ASSET_SHA,'v3_asset_sha256':V3_ASSET_SHA,'derivative_asset_sha256':sha(file(DERIVATIVE_PACKAGE)),'source_graph':g,'derivative_graph':q,'release_eligible':False})
    u.log('STUDIO_WATER_LOCAL_AIR_SPECTRUM_AUTHOR COMPLETE source_unchanged=1 volume_unchanged=1 default_disabled=1')

def fresh():
    author_file=out/'author.json';a=json.loads(author_file.read_text());assert a['status']=='AUTHORED_PENDING_FRESH';assert sha(file(DERIVATIVE_PACKAGE))==a['derivative_asset_sha256']
    original,src,g=verify_source();dst=lib.load_asset(DERIVATIVE_PACKAGE);assert isinstance(dst,u.Material);assert not MEL.recompile_material(dst);q=qualify(original,src,g,dst)
    assert not graph_differences(g,a['source_graph'],False) and not graph_differences(q,a['derivative_graph'],False)
    assert sha(file(DERIVATIVE_PACKAGE))==a['derivative_asset_sha256']
    write('fresh',{'status':'FRESH_GRAPH_VERIFIED_PENDING_RENDER','author_sha256':sha(author_file),'original_asset_sha256':ORIGINAL_ASSET_SHA,'v3_asset_sha256':V3_ASSET_SHA,'derivative_asset_sha256':a['derivative_asset_sha256'],'derivative_graph':q,'release_eligible':False})
    u.log('STUDIO_WATER_LOCAL_AIR_SPECTRUM_FRESH COMPLETE graph_verified=1 native_render_required=1')

flags=set(u.SystemLibrary.get_command_line().split());assert {'-unattended','-RenderOffscreen'}<=flags
assert ('-StudioWaterLocalAirSpectrumAuthor' in flags)!=('-StudioWaterLocalAirSpectrumFresh' in flags)
try:
    author() if '-StudioWaterLocalAirSpectrumAuthor' in flags else fresh()
except Exception:
    u.log_error(traceback.format_exc());raise
