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
from StudioInlandWater import ORIGINAL_PACKAGE,DERIVATIVE_PACKAGE,ORIGINAL_ASSET_SHA,ORIGINAL_CODE_SHA,patch,original_normalize
MEL=u.MaterialEditingLibrary; lib=u.EditorAssetLibrary; prop=u.MaterialProperty
out=root/'Saved/StudioInlandWaterOptics'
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
    pins={}
    for key in (prop.MP_BASE_COLOR,prop.MP_NORMAL,prop.MP_ROUGHNESS,prop.MP_OPACITY,prop.MP_SPECULAR):
        v=MEL.get_material_property_input_node(mat,key);assert v==node;pins[str(key)]=v.get_name()
    wpo=MEL.get_material_property_input_node(mat,prop.MP_WORLD_POSITION_OFFSET);assert isinstance(wpo,u.MaterialExpressionCustom)
    exprs=list(MEL.get_material_expressions(mat));vol=[e for e in exprs if isinstance(e,u.MaterialExpressionSingleLayerWaterMaterialOutput)];assert len(vol)==1
    def connections(e):
        names=MEL.get_material_expression_input_names(e);sources=MEL.get_inputs_for_material_expression(mat,e)
        assert len(names)==len(sources)
        return [[str(n),s.get_name() if s else None] for n,s in zip(names,sources)]
    # All volume inputs and original parameter defaults, including actual
    # absorption/scattering, phase and behind-water color, remain identical.
    vi=MEL.get_inputs_for_material_expression(mat,vol[0]);assert len(vi)==4 and all(vi)
    defaults={}
    for e in exprs:
        if isinstance(e,(u.MaterialExpressionScalarParameter,u.MaterialExpressionVectorParameter)):
            px=str(e.get_editor_property('parameter_name'));val=e.get_editor_property('default_value');defaults[px]=str(val)
    return {'source_code_sha256':hashlib.sha256(code.encode()).hexdigest(),'slots':pins,'wpo_code':original_normalize(wpo.get_editor_property('code')),
            'volume_connections':connections(vol[0]),'parameter_defaults':defaults,
            'all_connection_rows':sorted([[e.get_name(),e.get_class().get_name(),connections(e)] for e in exprs],key=lambda x:x[0])}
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
    return src,g

def write(name,payload):
    out.mkdir(parents=True,exist_ok=True);f=out/(name+'.json');assert not f.exists();f.write_text(json.dumps(payload,indent=2),encoding='utf-8')
def qualify(src,g,dst):
    n,c=source_code(src); expected=patch(c);k,h=source_code(dst);assert k!=n and h==expected
    observed=graph(dst); baseline=dict(g);actual=dict(observed);baseline.pop('source_code_sha256');actual.pop('source_code_sha256');assert baseline==actual,'Non-surface code, base pins, WPO, volume or inherited defaults changed'
    return observed

def author():
    assert not file(DERIVATIVE_PACKAGE).exists() and not lib.does_asset_exist(DERIVATIVE_PACKAGE)
    src,g=verify_source(); name=DERIVATIVE_PACKAGE.rsplit('/',1)[1]; path=DERIVATIVE_PACKAGE.rsplit('/',1)[0]
    dst=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,path,src);assert isinstance(dst,u.Material) and dst!=src
    node,_=source_code(dst);node.set_editor_property('code',patch(source_code(src)[1]))
    assert not MEL.recompile_material(dst); q=qualify(src,g,dst)
    assert lib.save_loaded_asset(dst,False);assert sha(file(ORIGINAL_PACKAGE))==ORIGINAL_ASSET_SHA
    write('author',{'status':'AUTHORED_PENDING_FRESH','original_asset_sha256':ORIGINAL_ASSET_SHA,'derivative_asset_sha256':sha(file(DERIVATIVE_PACKAGE)),'source_graph':g,'derivative_graph':q,'release_eligible':False})
    u.log('STUDIO_INLAND_WATER_AUTHOR COMPLETE source_unchanged=1 volume_unchanged=1')

def fresh():
    author_file=out/'author.json';a=json.loads(author_file.read_text());assert a['status']=='AUTHORED_PENDING_FRESH';assert sha(file(DERIVATIVE_PACKAGE))==a['derivative_asset_sha256']
    src,g=verify_source();dst=lib.load_asset(DERIVATIVE_PACKAGE);assert isinstance(dst,u.Material);assert not MEL.recompile_material(dst);q=qualify(src,g,dst)
    assert g==a['source_graph'] and q==a['derivative_graph'] and sha(file(DERIVATIVE_PACKAGE))==a['derivative_asset_sha256']
    write('fresh',{'status':'FRESH_GRAPH_VERIFIED_PENDING_RENDER','author_sha256':sha(author_file),'original_asset_sha256':ORIGINAL_ASSET_SHA,'derivative_asset_sha256':a['derivative_asset_sha256'],'derivative_graph':q,'release_eligible':False})
    u.log('STUDIO_INLAND_WATER_FRESH COMPLETE graph_verified=1 native_render_required=1')

flags=set(u.SystemLibrary.get_command_line().split());assert {'-unattended','-RenderOffscreen'}<=flags
assert ('-StudioInlandWaterAuthor' in flags)!=('-StudioInlandWaterFresh' in flags)
try:
    author() if '-StudioInlandWaterAuthor' in flags else fresh()
except Exception:
    u.log_error(traceback.format_exc());raise
