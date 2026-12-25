"""Guarded native author/fresh verification of one Studio-only water graph.
No original package alter, level save, game launch, or publication authority.
"""
from pathlib import Path
import hashlib,json,os,sys,traceback
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root==Path(os.environ['STUDIO_INLAND_WATER_PRIVATE_PROJECT']).resolve()
sys.path.insert(0,str(root/'Tools'))
# Import exact selected source helper from the isolated source branch, not an arbitrary installed module.
source_tools=Path(os.environ['STUDIO_INLAND_WATER_SOURCE_TOOLS']).resolve();assert source_tools.drive.upper()=='D:'
sys.path.insert(0,str(source_tools))
from StudioWaterClearFilmStudy import ORIGINAL_PACKAGE,DERIVATIVE_PACKAGE,ORIGINAL_ASSET_SHA,ORIGINAL_CODE_SHA,patch,original_normalize,graph_differences
MEL=u.MaterialEditingLibrary; lib=u.EditorAssetLibrary; prop=u.MaterialProperty
out=root/'Saved/StudioWaterClearFilmStudy'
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
    assert sha(file(ORIGINAL_PACKAGE))==ORIGINAL_ASSET_SHA
    registry=u.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous(['/Game/UnwrittenLands/Environment'],True)
    options=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
    # Actual native registry, not just header name map: no other private Game dependency may be missing.
    deps={str(x) for x in (registry.get_dependencies(u.Name(ORIGINAL_PACKAGE),options) or [])}
    assert all(not x.startswith('/Game/') or x==ORIGINAL_PACKAGE or file(x).is_file() for x in deps),deps
    src=lib.load_asset(ORIGINAL_PACKAGE);assert isinstance(src,u.Material)
    g=graph(src);assert g['source_code_sha256']==ORIGINAL_CODE_SHA
    prior=Path(os.environ['STUDIO_CLEAR_FILM_ORIGINAL_GRAPH_RECEIPT']).resolve()
    assert prior.drive.upper()=='D:' and sha(prior)=='1a85aeeb1a29662f17833072b7c0e6e1f588a79a54920d506795d6947c724b3c'
    historical=json.loads(prior.read_text(encoding='utf8'))
    assert historical['original_asset_sha256']==ORIGINAL_ASSET_SHA and not graph_differences(g,historical['source_graph'],False)
    assert g['volume_connections']==[['ScatteringCoefficients',18,'RGB'],['AbsorptionCoefficients',19,'RGB'],['PhaseG',20,''],['ColorScaleBehindWater',21,'']]

    return src,g

def write(name,payload):
    out.mkdir(parents=True,exist_ok=True);f=out/(name+'.json');assert not f.exists();f.write_text(json.dumps(payload,indent=2),encoding='utf-8')
def qualify(src,g,dst):
    n,c=source_code(src); expected=patch(c);k,h=source_code(dst);assert k!=n and h==expected
    observed=graph(dst); differences=graph_differences(g,observed)
    if differences:
        write('graph-rejection',{'differences':differences,'original_raw_names':g['raw_expression_names'],'duplicate_raw_names':observed['raw_expression_names']})
        raise AssertionError('Exact graph structural differences: '+','.join(differences))
    u.log('STUDIO_INLAND_WATER_GRAPH_EQUIVALENT actual_raw_name_delta='+str(g['raw_expression_names']!=observed['raw_expression_names']))
    return observed

def author():
    assert not file(DERIVATIVE_PACKAGE).exists() and not lib.does_asset_exist(DERIVATIVE_PACKAGE)
    src,g=verify_source(); name=DERIVATIVE_PACKAGE.rsplit('/',1)[1]; path=DERIVATIVE_PACKAGE.rsplit('/',1)[0]
    dst=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,path,src);assert isinstance(dst,u.Material) and dst!=src
    node,_=source_code(dst);node.set_editor_property('code',patch(source_code(src)[1]))
    assert not MEL.recompile_material(dst); q=qualify(src,g,dst)
    assert lib.save_loaded_asset(dst,False);assert sha(file(ORIGINAL_PACKAGE))==ORIGINAL_ASSET_SHA
    write('author',{'status':'AUTHORED_PENDING_FRESH','original_asset_sha256':ORIGINAL_ASSET_SHA,'derivative_asset_sha256':sha(file(DERIVATIVE_PACKAGE)),'source_graph':g,'derivative_graph':q,'release_eligible':False})
    u.log('STUDIO_CLEAR_FILM_AUTHOR COMPLETE source_unchanged=1 volume_unchanged=1')

def fresh():
    author_file=out/'author.json';a=json.loads(author_file.read_text());assert a['status']=='AUTHORED_PENDING_FRESH';assert sha(file(DERIVATIVE_PACKAGE))==a['derivative_asset_sha256']
    src,g=verify_source();dst=lib.load_asset(DERIVATIVE_PACKAGE);assert isinstance(dst,u.Material);assert not MEL.recompile_material(dst);q=qualify(src,g,dst)
    assert not graph_differences(g,a['source_graph'],False) and not graph_differences(q,a['derivative_graph'],False) and sha(file(DERIVATIVE_PACKAGE))==a['derivative_asset_sha256']
    write('fresh',{'status':'FRESH_GRAPH_VERIFIED_PENDING_RENDER','author_sha256':sha(author_file),'original_asset_sha256':ORIGINAL_ASSET_SHA,'derivative_asset_sha256':a['derivative_asset_sha256'],'derivative_graph':q,'release_eligible':False})
    u.log('STUDIO_CLEAR_FILM_FRESH COMPLETE graph_verified=1 native_render_required=1')

flags=set(u.SystemLibrary.get_command_line().split());assert {'-unattended','-RenderOffscreen'}<=flags
assert ('-StudioClearFilmAuthor' in flags)!=('-StudioClearFilmFresh' in flags)
try:
    author() if '-StudioClearFilmAuthor' in flags else fresh()
except Exception:
    u.log_error(traceback.format_exc());raise
