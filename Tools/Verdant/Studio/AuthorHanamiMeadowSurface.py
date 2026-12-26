"""Owner-staged isolated renderer author/fresh only; not executed by source tests.
Original Spring master plus its exact verified closure is copied independently.
No geometry, save, source asset, or current runtime mutation.
"""
from pathlib import Path
import hashlib,json,os,sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioHanamiHabitatMosaic import HLSL as BASE
from StudioHanamiMeadowSurface import HLSL
R=Path(r'D:\UnwrittenLands');ROOT=R/'StudioHanamiMeadowSurfaceAuthor01';assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==ROOT
MODE=os.environ['STUDIO_HANAMI_MEADOW_SURFACE_MODE'];assert MODE in ('author','fresh')
def sha(p):
 with p.open('rb')as f:return hashlib.file_digest(f,'sha256').hexdigest()
P=u.MaterialProperty;ea=u.EditorAssetLibrary;lib=u.MaterialEditingLibrary
SRC='/Game/Foundry/StudioTerrain/HanamiHabitatMosaic/M_HanamiHabitatMosaic';DST='/Game/Foundry/StudioTerrain/HanamiMeadowSurface/M_HanamiMeadowSurface'
PKG='Content/Foundry/StudioTerrain/HanamiMeadowSurface/M_HanamiMeadowSurface.uasset';OUTDIR=ROOT/'Content/Foundry/StudioTerrain/HanamiMeadowSurface';FOLDER='/Game/Foundry/StudioTerrain/HanamiMeadowSurface';E=ROOT/'Saved/HanamiMeadowSurface';PLAN=E/'admission.json';assert sha(PLAN)==os.environ['STUDIO_HANAMI_MEADOW_SURFACE_PLAN_SHA256']
plan=json.loads(PLAN.read_bytes());assert plan['status']=='PRIVATE_EXACT_HANAMI_MEADOW_SURFACE_AUTHOR_APPROVED' and plan['root']==str(ROOT) and not plan['release_eligible']
old_packages={p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'Content').rglob('*.uasset') if not p.is_relative_to(OUTDIR)};assert old_packages==plan['original_packages']
out=E/(MODE+'.json');assert not out.exists()
base=u.load_asset(SRC);assert isinstance(base,u.Material) and base.get_path_name()==SRC+'.M_HanamiHabitatMosaic'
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
bc,original_wires=graph(base);assert len(original_wires)==35 and bc.get_editor_property('code').replace('\r','')==BASE
source=R/'HanamiGrass001PBR2K01';prov=source/'provenance.json';assert sha(prov)==plan['source_provenance_sha256']=='f0a759c70c161b45d3d2855d9c61a506c2b16bb376887562255ea8378cd10096'
provenance=json.loads(prov.read_bytes());assert provenance['asset']=='Grass001' and provenance['source_metres']==1.4 and provenance['source_color_statistics']['green_dominant_fraction_gt8']>.90
tex={}
tools=u.AssetToolsHelpers.get_asset_tools()
for param,src,name in (('MeadowBase',provenance['raw']['Color'],'T_Grass001Base'),('MeadowNormal',provenance['raw']['NormalDX'],'T_Grass001Normal'),('MeadowORH',provenance['packed_orh'],'T_Grass001ORH')):
 assert sha(source/src['file'])==src['sha256'];path=FOLDER+'/'+name
 if MODE=='author':
  assert not ea.does_asset_exist(path);task=u.AssetImportTask()
  for k,v in dict(filename=str(source/src['file']),destination_path=FOLDER,destination_name=name,automated=True,replace_existing=False,save=False).items():task.set_editor_property(k,v)
  tools.import_asset_tasks([task])
 t=u.load_asset(path);assert isinstance(t,u.Texture2D) and t.get_path_name()==path+'.'+name
 compression=u.TextureCompressionSettings.TC_DEFAULT if param.endswith('Base')else u.TextureCompressionSettings.TC_NORMALMAP if param.endswith('Normal')else u.TextureCompressionSettings.TC_MASKS
 if MODE=='author':
  t.set_editor_property('srgb',param.endswith('Base'));t.set_editor_property('compression_settings',compression)
  t.set_editor_property('address_x',u.TextureAddress.TA_WRAP);t.set_editor_property('address_y',u.TextureAddress.TA_WRAP)
  if param.endswith('Normal'):t.set_editor_property('flip_green_channel',False)
  assert ea.save_loaded_asset(t,False)
 assert t.get_editor_property('srgb')==param.endswith('Base') and t.get_editor_property('compression_settings')==compression
 assert t.get_editor_property('address_x')==t.get_editor_property('address_y')==u.TextureAddress.TA_WRAP
 if param.endswith('Normal'):assert not t.get_editor_property('flip_green_channel')
 tags={str(k):str(v)for k,v in ea.get_tag_values(path).items()};assert tags.get('Dimensions')=='2048x2048'and tags.get('IsSourceValid','true').lower() in ('true','1'),(name,tags)
 tex[param]=t
if MODE=='author':
 assert not ea.does_asset_exist(DST) and not (ROOT/PKG).exists();mat=ea.duplicate_asset(SRC,DST);assert isinstance(mat,u.Material)
 c,w=graph(mat);assert w==original_wires;c.set_editor_property('code',HLSL)
 scalar=lib.create_material_expression(mat,u.MaterialExpressionScalarParameter,-700,400);assert scalar
 scalar.set_editor_property('parameter_name','StudioMeadowSurfaceActive');scalar.set_editor_property('default_value',0.)
 assert lib.add_custom_input(c,'StudioMeadowSurfaceActive')==35 and lib.connect_material_expressions(scalar,'',c,'StudioMeadowSurfaceActive')
 for n,t in tex.items():
  samp=u.MaterialSamplerType.SAMPLERTYPE_COLOR if n.endswith('Base')else u.MaterialSamplerType.SAMPLERTYPE_NORMAL if n.endswith('Normal')else u.MaterialSamplerType.SAMPLERTYPE_MASKS
  node=lib.create_material_expression(mat,u.MaterialExpressionTextureObjectParameter);assert node
  node.set_editor_property('parameter_name',n);node.set_editor_property('texture',t);node.set_editor_property('sampler_type',samp)
  count=len(lib.get_material_expression_input_names(c));assert lib.add_custom_input(c,n)==count and lib.connect_material_expressions(node,'',c,n)
else:mat=u.load_asset(DST)
assert isinstance(mat,u.Material) and mat.get_path_name()==DST+'.M_HanamiMeadowSurface';c,w=graph(mat)
assert c.get_editor_property('code').replace('\r','')==HLSL and len(w)==39
assert w.pop('StudioMeadowSurfaceActive')[2]==['StudioMeadowSurfaceActive',0.]
for n,t in tex.items():
 v=w.pop(n);assert v[0]=='MaterialExpressionTextureObjectParameter' and v[2][0]==n and v[2][1]==t.get_path_name()
assert w==original_wires and w['StudioMappedPigmentActive'][2]==['StudioMappedPigmentActive',0.] and w['StudioMappedHabitat'][2]==[2,1.,1.]
assert not list(lib.recompile_material(mat))
if MODE=='author':assert ea.save_loaded_asset(mat,False)
assert {p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'Content').rglob('*.uasset') if not p.is_relative_to(OUTDIR)}==old_packages
files={p.relative_to(ROOT).as_posix():sha(p)for p in OUTDIR.glob('*.uasset')};assert len(files)==4
receipt=dict(status='AUTHORED_PENDING_FRESH' if MODE=='author' else 'FRESH_NATIVE_HANAMI_MEADOW_SURFACE_GRAPH_PENDING_RENDER',files=files,source_provenance_sha256=sha(prov),texture_bindings=24,custom_wires=39,source_tile_m=1.4,plan_sha256=sha(PLAN),source_sha256=old_packages['Content/'+SRC.removeprefix('/Game/')+'.uasset'],new_package=PKG,new_sha256=sha(ROOT/PKG),original_wires=original_wires,source_pbr_unchanged=True,geometry_unchanged=True,native_uv2_role_mapping_pending=True,default_scalar_zero=True,release_eligible=False)
if MODE=='fresh':
 old=json.loads((E/'author.json').read_bytes());assert old['files']==receipt['files'] and old['new_sha256']==receipt['new_sha256'] and old['original_wires']==original_wires and old['plan_sha256']==sha(PLAN);receipt['author_sha256']=sha(E/'author.json')
with out.open('x',encoding='utf8')as f:json.dump(receipt,f,sort_keys=True,indent=2)
