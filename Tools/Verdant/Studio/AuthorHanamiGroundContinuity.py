"""Owner-staged isolated renderer author/fresh only; not executed by source tests.
Original Meadow master plus its exact verified closure is copied independently.
No geometry, save, source asset, or current runtime mutation.
"""
from pathlib import Path
import hashlib,json,os,sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioHanamiLitterCoat import HLSL as BASE
from StudioHanamiGroundContinuity import HLSL
R=Path(r'D:\UnwrittenLands');ROOT=R/'StudioHanamiGroundContinuityAuthor01';assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==ROOT
MODE=os.environ['STUDIO_HANAMI_GROUND_CONTINUITY_MODE'];assert MODE in ('author','fresh')
def sha(p):
 with p.open('rb')as f:return hashlib.file_digest(f,'sha256').hexdigest()
P=u.MaterialProperty;ea=u.EditorAssetLibrary;lib=u.MaterialEditingLibrary
SRC='/Game/Foundry/StudioTerrain/HanamiLitterCoat/M_HanamiLitterCoat';DST='/Game/Foundry/StudioTerrain/HanamiGroundContinuity/M_HanamiGroundContinuity'
PKG='Content/Foundry/StudioTerrain/HanamiGroundContinuity/M_HanamiGroundContinuity.uasset';E=ROOT/'Saved/HanamiGroundContinuity';PLAN=E/'admission.json';assert sha(PLAN)==os.environ['STUDIO_HANAMI_GROUND_CONTINUITY_PLAN_SHA256']
plan=json.loads(PLAN.read_bytes());assert plan['status']=='PRIVATE_EXACT_HANAMI_GROUND_CONTINUITY_AUTHOR_APPROVED' and plan['root']==str(ROOT) and not plan['release_eligible']
old_packages={p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'Content').rglob('*.uasset') if p.relative_to(ROOT).as_posix()!=PKG};assert old_packages==plan['original_packages']
out=E/(MODE+'.json');assert not out.exists()
base=u.load_asset(SRC);assert isinstance(base,u.Material) and base.get_path_name()==SRC+'.M_HanamiLitterCoat'
def graph(mat):
 c=lib.get_material_property_input_node(mat,P.MP_BASE_COLOR);assert isinstance(c,u.MaterialExpressionCustom)
 assert all(lib.get_material_property_input_node(mat,q)==c for q in (P.MP_NORMAL,P.MP_ROUGHNESS,P.MP_AMBIENT_OCCLUSION))
 assert not any(lib.get_material_property_input_node(mat,q) for q in (P.MP_WORLD_POSITION_OFFSET,P.MP_PIXEL_DEPTH_OFFSET,P.MP_EMISSIVE_COLOR))
 assert mat.get_editor_property('blend_mode')==u.BlendMode.BLEND_OPAQUE and mat.get_editor_property('shading_model')==u.MaterialShadingModel.MSM_DEFAULT_LIT and mat.get_editor_property('tangent_space_normal') and not mat.get_editor_property('two_sided')
 names=list(map(str,lib.get_material_expression_input_names(c)));nodes=list(lib.get_inputs_for_material_expression(mat,c));outs=list(map(str,lib.get_input_node_output_names_for_material_expression(c)));assert len(names)==len(nodes)==len(outs)
 wires={}
 for name,n,o in zip(names,nodes,outs):
  value=None
  if isinstance(n,u.MaterialExpressionScalarParameter):value=[str(n.get_editor_property('parameter_name')),n.get_editor_property('default_value')]
  elif isinstance(n,u.MaterialExpressionTextureObjectParameter):value=[str(n.get_editor_property('parameter_name')),n.get_editor_property('texture').get_path_name(),str(n.get_editor_property('sampler_type'))]
  elif isinstance(n,u.MaterialExpressionTextureCoordinate):value=[n.get_editor_property('coordinate_index'),n.get_editor_property('u_tiling'),n.get_editor_property('v_tiling')]
  else:assert isinstance(n,u.MaterialExpressionVertexColor)
  wires[name]=[n.get_class().get_name(),o,value]
 return c,wires
assert sha(ROOT/'Content/Foundry/StudioTerrain/HanamiLitterCoat/M_HanamiLitterCoat.uasset')=='9de423eefb731f66c6258739cc34f50a756b70b9c7ca39a06b4bb4f9a9ddb5f8'
bc,original_wires=graph(base);assert len(original_wires)==41 and bc.get_editor_property('code').replace('\r','')==BASE
if MODE=='author':
 assert not ea.does_asset_exist(DST) and not (ROOT/PKG).exists();mat=ea.duplicate_asset(SRC,DST);assert isinstance(mat,u.Material)
 c,w=graph(mat);assert w==original_wires
 c.set_editor_property('code',HLSL)
 scalar=lib.create_material_expression(mat,u.MaterialExpressionScalarParameter,-700,550);assert scalar
 scalar.set_editor_property('parameter_name','StudioFarSubstrateActive');scalar.set_editor_property('default_value',0.)
 assert lib.add_custom_input(c,'StudioFarSubstrateActive')==41 and lib.connect_material_expressions(scalar,'',c,'StudioFarSubstrateActive')
 uv=lib.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-700,700);assert uv
 uv.set_editor_property('coordinate_index',1)
 assert lib.add_custom_input(c,'StudioMappedFarSubstrate')==42 and lib.connect_material_expressions(uv,'',c,'StudioMappedFarSubstrate')
else:mat=u.load_asset(DST)
assert isinstance(mat,u.Material) and mat.get_path_name()==DST+'.M_HanamiGroundContinuity';c,w=graph(mat)
assert c.get_editor_property('code').replace('\r','')==HLSL and len(w)==43
assert w.pop('StudioFarSubstrateActive')[2]==['StudioFarSubstrateActive',0.] and w.pop('StudioMappedFarSubstrate')[2]==[1,1.,1.]
assert w['StudioLitterCoatActive'][2]==['StudioLitterCoatActive',0.] and w['StudioMappedLitter'][2]==[3,1.,1.]
assert w==original_wires and w['StudioMappedPigmentActive'][2]==['StudioMappedPigmentActive',0.] and w['StudioMappedHabitat'][2]==[2,1.,1.] and w['StudioMeadowSurfaceActive'][2]==['StudioMeadowSurfaceActive',0.]
assert not list(lib.recompile_material(mat))
if MODE=='author':assert ea.save_loaded_asset(mat,False)
assert {p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'Content').rglob('*.uasset') if p.relative_to(ROOT).as_posix()!=PKG}==old_packages
receipt=dict(status='AUTHORED_PENDING_FRESH' if MODE=='author' else 'FRESH_NATIVE_HANAMI_GROUND_CONTINUITY_GRAPH_PENDING_RENDER',plan_sha256=sha(PLAN),source_sha256=old_packages['Content/'+SRC.removeprefix('/Game/')+'.uasset'],new_package=PKG,new_sha256=sha(ROOT/PKG),custom_wires=len(w)+2,texture_bindings=sum(x[0]=="MaterialExpressionTextureObjectParameter" for x in original_wires.values()),far_uv_coordinate_index=1,coat_uv_coordinate_index=3,original_wires=original_wires,source_pbr_unchanged=True,geometry_unchanged=True,native_dual_map_pending=True,default_scalar_zero=True,release_eligible=False)
if MODE=='fresh':
 old=json.loads((E/'author.json').read_bytes());assert old['new_sha256']==receipt['new_sha256'] and old['original_wires']==original_wires and old['plan_sha256']==sha(PLAN);receipt['author_sha256']=sha(E/'author.json')
with out.open('x',encoding='utf8')as f:json.dump(receipt,f,sort_keys=True,indent=2)
