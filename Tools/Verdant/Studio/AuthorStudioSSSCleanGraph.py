"""Private conventional native SSS controls using exact existing scan textures and rooted wind."""
import hashlib,json,os,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Lantern'))
from GrassDurable import effective_surface,effective_base
from LivingGroundWind import WIND,COLOR
R=Path(r'D:\UnwrittenLands\WildwoodStudioSSSCleanGraph');root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
phase=os.environ.get('UNWRITTEN_STUDIO_SSS_CLEAN_GRAPH')
assert root==R and phase in ('author','fresh')
d=root/'Saved/StudioSSSCleanGraph';manifest=d/'selected-content.json';adm=d/'admission.json'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
a=json.loads(adm.read_bytes());assert a['selected_content_sha256']==sha(manifest) and not a['publication_authority']
ledger=json.loads(manifest.read_bytes())['files'];folder='/Game/Foundry/StudioSSSCleanGraph';sink=root/'Content/Foundry/StudioSSSCleanGraph'
lib=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools();assets=u.EditorAssetLibrary;P=u.MaterialProperty
def intact():
 for row in ledger:
  p=root/row['path'];assert p.resolve()==p and p.stat().st_size==row['bytes'] and sha(p)==row['sha256']
def master(mi):
 while isinstance(mi,u.MaterialInstanceConstant):mi=mi.get_editor_property('parent');assert mi
 assert isinstance(mi,u.Material);return mi
def read_source(role):
 mi=u.load_asset('/Game/Foundry/RuntimeFoliage/LivingGround/MI_Living'+role);assert isinstance(mi,u.MaterialInstanceConstant)
 m=master(mi);assert not m.get_editor_property('use_material_attributes')
 surf=effective_surface(mi,lib);p=surf['scalar'];v=surf['vector'];sw=surf['static_switch']
 expected={'DisableSwitchNaniteTransformUV':True,'bHasIridescence':False,'bHasBaseColorTexture':True,'bHasMetallicRoughnessTexture':True,'bHasEmissiveTexture':False,'bHasNormalTexture':True,'bHasOcclusionTexture':False,'bHasSpecularTexture':False,'bHasAnisotropyTextureAndOrRotation':False}
 assert sw==expected
 assert all(p[k]==x for k,x in {'MetallicFactor':0.,'RoughnessFactor':1.,'NormalScale':1.,'SpecularFactor':1.,'IOR':1.5,'OcclusionStrength':1.,'AlphaCutoff':0. if role=='Grass' else .5,'IridescenceFactor':0.,'AnisotropyStrength':0.}.items())
 assert v['BaseColorFactor']==[1.,1.,1.,1.] and v['EmissiveFactor']==[0.,0.,0.,1.]
 assert p['LivingGroundKind']==(1. if role=='Grass' else 2.) and all(p[k]==0. for k in ('LivingGroundRootZ','LivingGroundHeight','LivingGroundRootX','LivingGroundRootY'))
 for stem in ('BaseColorTexture','NormalTexture','MetallicRoughnessTexture'):
  assert p[stem+'_Rotation']==p[stem+'_TexCoord']==0. and v[stem+'_OffsetScale']==[0.,0.,1.,1.] and v[stem+'_TilingMethod']==[0.,0.,0.,0.]
 base=lib.get_material_property_input_node(m,P.MP_BASE_COLOR);wind=lib.get_material_property_input_node(m,P.MP_WORLD_POSITION_OFFSET)
 assert isinstance(base,u.MaterialExpressionCustom) and base.get_editor_property('code').replace('\r','')==COLOR
 assert isinstance(wind,u.MaterialExpressionCustom) and wind.get_editor_property('code').replace('\r','')==WIND
 mask=lib.get_material_property_input_node(m,P.MP_OPACITY_MASK);assert isinstance(mask,u.MaterialExpressionMaterialFunctionCall) and str(lib.get_material_property_input_node_output_name(m,P.MP_OPACITY_MASK))=='OpacityMask'
 blend=effective_base(mi,'blend_mode',u);assert blend==(u.BlendMode.BLEND_OPAQUE if role=='Grass' else u.BlendMode.BLEND_MASKED)
 assert effective_base(mi,'shading_model',u)==u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE and effective_base(mi,'two_sided',u)
 tex={k:u.load_asset(surf['texture'][k]) for k in ('BaseColorTexture','NormalTexture','MetallicRoughnessTexture')}
 assert all(isinstance(x,u.Texture2D) for x in tex.values())
 assert tex['BaseColorTexture'].get_editor_property('srgb') and not tex['NormalTexture'].get_editor_property('srgb') and not tex['MetallicRoughnessTexture'].get_editor_property('srgb')
 assert tex['NormalTexture'].get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_NORMALMAP
 return mi,tex,blend,surf
def create(role,arm,tex,blend):
 m=tools.create_asset('M_'+role+arm,folder,u.Material,u.MaterialFactoryNew());assert isinstance(m,u.Material)
 m.set_editor_property('two_sided',True);m.set_editor_property('blend_mode',blend);m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
 m.set_editor_property('max_world_position_offset_displacement',45.)
 if role=='Fern':m.set_editor_property('opacity_mask_clip_value',.5) # identical glTF alphaCutoff; actual silhouette A/B still mandatory
 def node(typ,**props):
  n=lib.create_material_expression(m,typ);assert n
  for k,v in props.items():n.set_editor_property(k,v)
  return n
 def prop(n,out,k):assert lib.connect_material_property(n,out,k)
 def link(a,out,b,pin):assert lib.connect_material_expressions(a,out,b,pin)
 def custom(code,pins):
  n=node(u.MaterialExpressionCustom,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
  n.set_editor_property('inputs',[]);assert not list(lib.get_material_expression_input_names(n))
  for i,(name,expr,out) in enumerate(pins):assert lib.add_custom_input(n,name)==i;link(expr,out,n,name)
  return n
 diffuse=node(u.MaterialExpressionTextureSample,texture=tex['BaseColorTexture'],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
 normal=node(u.MaterialExpressionTextureSample,texture=tex['NormalTexture'],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
 rough=node(u.MaterialExpressionTextureSample,texture=tex['MetallicRoughnessTexture'],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
 pigment=custom(COLOR,[('Pigment',diffuse,'RGB')]);prop(pigment,'',P.MP_BASE_COLOR)
 prop(normal,'RGB',P.MP_NORMAL);prop(rough,'G',P.MP_ROUGHNESS)
 for v,slot in ((0.,P.MP_METALLIC),(.5,P.MP_SPECULAR),(1.,P.MP_AMBIENT_OCCLUSION),(0.,P.MP_EMISSIVE_COLOR)):
  prop(node(u.MaterialExpressionConstant,r=v),'',slot)
 if role=='Fern':prop(diffuse,'A',P.MP_OPACITY_MASK)
 mul=node(u.MaterialExpressionMultiply);gain=node(u.MaterialExpressionConstant,r=.65 if arm=='Positive' else 0.)
 link(pigment,'',mul,'A');link(gain,'',mul,'B');prop(mul,'',P.MP_SUBSURFACE_COLOR)
 cp=lambda key,i:node(u.MaterialExpressionScalarParameter,parameter_name=key,default_value=0.,use_custom_primitive_data=True,primitive_data_index=i)
 mpc=u.load_asset('/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind');assert isinstance(mpc,u.MaterialParameterCollection)
 pins=[('LocalCm',node(u.MaterialExpressionLocalPosition),'XYZ'),('RootZ',cp('LivingGroundRootZ',20),''),('PlantHeight',cp('LivingGroundHeight',21),''),('RootX',cp('LivingGroundRootX',22),''),('RootY',cp('LivingGroundRootY',23),''),('Clock',node(u.MaterialExpressionTime),''),('StemKind',node(u.MaterialExpressionConstant,r=1. if role=='Grass' else 2.),''),('WindVelocity',node(u.MaterialExpressionCollectionParameter,collection=mpc,parameter_name='WindVelocity'),'')]
 prop(custom(WIND,pins),'',P.MP_WORLD_POSITION_OFFSET)
 for usage in (u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,u.MaterialUsage.MATUSAGE_NANITE):
  if not lib.has_material_usage(m,usage):lib.set_base_material_usage(m,usage,True)
  assert lib.has_material_usage(m,usage)
 assert not lib.recompile_material(m);assert assets.save_loaded_asset(m,False)
 return m
def verify(role,arm,m,tex,blend):
 assert isinstance(m,u.Material) and not m.get_editor_property('use_material_attributes')
 assert m.get_editor_property('two_sided') and m.get_editor_property('blend_mode')==blend and m.get_editor_property('shading_model')==u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE
 assert abs(m.get_editor_property('max_world_position_offset_displacement')-45.)<.001
 for usage in (u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,u.MaterialUsage.MATUSAGE_NANITE):assert lib.has_material_usage(m,usage)
 def root(p):return lib.get_material_property_input_node(m,p)
 def links(n):return list(lib.get_inputs_for_material_expression(m,n))
 base=root(P.MP_BASE_COLOR);assert isinstance(base,u.MaterialExpressionCustom) and base.get_editor_property('code').replace('\r','')==COLOR
 d=links(base);assert len(d)==1 and isinstance(d[0],u.MaterialExpressionTextureSample) and d[0].get_editor_property('texture')==tex['BaseColorTexture']
 for prop,key,pin in ((P.MP_NORMAL,'NormalTexture','RGB'),(P.MP_ROUGHNESS,'MetallicRoughnessTexture','G')):
  q=root(prop);assert isinstance(q,u.MaterialExpressionTextureSample) and q.get_editor_property('texture')==tex[key] and str(lib.get_material_property_input_node_output_name(m,prop))==pin
 mask=root(P.MP_OPACITY_MASK)
 if role=='Fern':assert mask==d[0] and str(lib.get_material_property_input_node_output_name(m,P.MP_OPACITY_MASK))=='A' and abs(m.get_editor_property('opacity_mask_clip_value')-.5)<1e-6
 else:assert not mask
 for slot,expect in ((P.MP_METALLIC,0.),(P.MP_SPECULAR,.5),(P.MP_AMBIENT_OCCLUSION,1.),(P.MP_EMISSIVE_COLOR,0.)):
  n=root(slot);assert isinstance(n,u.MaterialExpressionConstant) and abs(n.get_editor_property('r')-expect)<1e-6
 s=root(P.MP_SUBSURFACE_COLOR);assert isinstance(s,u.MaterialExpressionMultiply)
 q=links(s);assert len(q)==2 and q[0]==base and isinstance(q[1],u.MaterialExpressionConstant) and abs(q[1].get_editor_property('r')-(.65 if arm=='Positive' else 0.))<1e-6
 wind=root(P.MP_WORLD_POSITION_OFFSET);assert isinstance(wind,u.MaterialExpressionCustom) and wind.get_editor_property('code').replace('\r','')==WIND
 inp=links(wind);assert list(lib.get_material_expression_input_names(wind))==['LocalCm','RootZ','PlantHeight','RootX','RootY','Clock','StemKind','WindVelocity']
 params={str(x.get_editor_property('parameter_name')):x for x in inp if isinstance(x,u.MaterialExpressionScalarParameter)}
 assert len(params)==4 and all(params[k].get_editor_property('use_custom_primitive_data') and params[k].get_editor_property('primitive_data_index')==i for k,i in [('LivingGroundRootZ',20),('LivingGroundHeight',21),('LivingGroundRootX',22),('LivingGroundRootY',23)])
 coll=[x for x in inp if isinstance(x,u.MaterialExpressionCollectionParameter)];assert len(coll)==1 and str(coll[0].get_editor_property('parameter_name'))=='WindVelocity' and coll[0].get_editor_property('collection').get_path_name().endswith('MPC_LivingGroundWind.MPC_LivingGroundWind')
 stem=[x for x in inp if isinstance(x,u.MaterialExpressionConstant)];assert len(stem)==1 and stem[0].get_editor_property('r')==(1. if role=='Grass' else 2.)
 return {'material':m.get_path_name(),'textures':{k:v.get_path_name() for k,v in tex.items()},'blend':str(blend),'source_pigment_code_unchanged':True,'alpha_cutoff':.5 if role=='Fern' else None,'source_silhouette_requires_render':True,'factor':.65 if arm=='Positive' else 0.,'exact_root_wind_code':True,'wpo_bound_cm':45.,'native_material_graph':True}
intact()
if phase=='author':assert not sink.exists();assets.make_directory(folder)
else:
 before=json.loads((d/'author.json').read_bytes());assert before['phase']=='author'
 for row in before['files']:assert sha(root/row['path'])==row['sha256']
out={}
for role in ('Grass','Fern'):
 mi,tex,blend,surf=read_source(role)
 for arm in ('Positive','Negative'):
  m=create(role,arm,tex,blend) if phase=='author' else u.load_asset(folder+'/M_'+role+arm)
  out[role+arm]=verify(role,arm,m,tex,blend)
files=[{'path':p.relative_to(root).as_posix(),'bytes':p.stat().st_size,'sha256':sha(p)} for p in sorted(sink.rglob('*')) if p.is_file()]
assert len(files)==4 and all(x['path'].endswith('.uasset') for x in files)
if phase=='fresh':assert before['files']==files and before['controls']==out
intact()
with (d/(phase+'.json')).open('x',encoding='utf8') as f:json.dump({'phase':phase,'controls':out,'files':files,'source_unchanged':True,'source_pbr_equivalence_requires_render':True,'publication_authority':False,'release_eligible':False,'rendered_pixels_qualified':False},f,indent=2)
u.log('STUDIO_SSS_CLEAN_GRAPH COMPLETE phase='+phase+' controls=4 packages=4 pixels=0 release=0')
