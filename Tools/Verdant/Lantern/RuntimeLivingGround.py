"""Private native artist: preserve actual scan inputs, add rooted wind and leaf response."""
import json,hashlib,os,sys
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\LanternLivingGroundStudy')
assert os.environ.get('UNWRITTEN_LANTERN_LIVING_GROUND_AUTHOR')=='1'
sys.path.insert(0,str(Path(r'D:\UnwrittenLands\LanternLivingGround\Tools\Verdant\Lantern')))
from LivingGroundWind import WIND,COLOR
from GrassDurable import effective_surface
assets=u.EditorAssetLibrary;lib=u.MaterialEditingLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
receipt=root/'Saved/LanternPrivate/receipt.json'
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
assert sha(receipt)=='002a28766da8cb875a6144054f5359fd85c38e5b30142c769339f4514925e11e'
original=json.loads(receipt.read_text())
def intact():
 for r in original['files']:
  f=root/r['package'];assert f.resolve().is_relative_to(root/'Content') and f.stat().st_size==r['bytes'] and sha(f)==r['sha256'],r['package']
intact()
folder='/Game/Foundry/RuntimeFoliage/LivingGround'
assert not any((root/'Content/Foundry/RuntimeFoliage/LivingGround').glob('*.uasset'))
assets.make_directory(folder)
mcp=tools.create_asset('MPC_LivingGroundWind',folder,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew())
assert isinstance(mcp,u.MaterialParameterCollection)
# Collection is independent of the tree-wind collection. World wind m/s, not elapsed time.
param=u.CollectionVectorParameter();param.set_editor_property('parameter_name','WindVelocity')
param.set_editor_property('default_value',u.LinearColor(0,0,0,0));mcp.set_editor_property('vector_parameters',[param])
assert assets.save_loaded_asset(mcp,False)
def node(mat,typ,**props):
 n=lib.create_material_expression(mat,typ);assert n
 for k,v in props.items():n.set_editor_property(k,v)
 return n
def connect(src,out,dst,pin):
 assert lib.connect_material_expressions(src,out,dst,pin),(src.get_name(),out,dst.get_name(),pin)
def output(n,name):
 names=list(lib.get_material_expression_output_names(n))
 return next(x for x in names if str(x).replace(' ','').lower()==name.replace(' ','').lower())
def input_pin(n,name):
 names=list(lib.get_material_expression_input_names(n))
 return next(x for x in names if str(x).replace(' ','').lower()==name.replace(' ','').lower())
def custom(mat,code,pins):
 n=node(mat,u.MaterialExpressionCustom,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
 for name,expr,out in pins:
  lib.add_custom_input(n,name);connect(expr,out,n,name)
 return n
def const(mat,value):
 return node(mat,u.MaterialExpressionScalarParameter,parameter_name='LivingGroundKind',default_value=value)
def scalar_cpd(mat,name,index):
 return node(mat,u.MaterialExpressionScalarParameter,parameter_name=name,default_value=0.,use_custom_primitive_data=True,primitive_data_index=index)
def source_graph(mat,sp,role):
 guide=[('LocalCm',node(mat,u.MaterialExpressionLocalPosition),'XYZ'),('RootZ',scalar_cpd(mat,'LivingGroundRootZ',20),''),
        ('PlantHeight',scalar_cpd(mat,'LivingGroundHeight',21),''),('Clock',node(mat,u.MaterialExpressionTime),''),
        ('RootX',scalar_cpd(mat,'LivingGroundRootX',22),''),('RootY',scalar_cpd(mat,'LivingGroundRootY',23),''),
        ('StemKind',const(mat,role),'')]
 wind=node(mat,u.MaterialExpressionCollectionParameter,collection=mcp,parameter_name='WindVelocity')
 guide.append(('WindVelocity',wind,''))
 motion=custom(mat,WIND,guide)
 prop=u.MaterialProperty
 # Preserve the imported graph and all unrelated properties, including the
 # opacity mask, normal, packed roughness, emissive and texture transforms.
 if mat.get_editor_property('use_material_attributes'):
  attrs=prop.MP_MATERIAL_ATTRIBUTES
  old=lib.get_material_property_input_node(mat,attrs);assert old
  old_out=lib.get_material_property_input_node_output_name(mat,attrs)
  gu=lambda x:u.Guid(a=x[0],b=x[1],c=x[2],d=x[3])
  base=gu((0x69B8D336,0x16ED4D49,0x9AA49729,0x2F050F7A))
  wpo=gu((0xF905F895,0xD5814314,0x916D2434,0x8C40CE9E))
  subsurface=gu((0x5B8FC679,0x51CE4082,0x9D777BEE,0xF4F72C44))
  # Native GUIDs from installed FMaterialAttributeDefinitionMap.
  get=node(mat,u.MaterialExpressionGetMaterialAttributes,attribute_get_types=[base,wpo])
  # UE5.9 GetMaterialAttributes::GetInputName is NAME_None; the
  # documented empty input name selects its single attributes input.
  connect(old,old_out,get,'')
  pigment=custom(mat,COLOR,[('Pigment',get,output(get,'BaseColor'))])
  add=node(mat,u.MaterialExpressionAdd)
  connect(get,output(get,'WorldPositionOffset'),add,'A');connect(motion,'',add,'B')
  transmission=custom(mat,'return saturate(Pigment*.65);',[('Pigment',pigment,'')])
  setnode=node(mat,u.MaterialExpressionSetMaterialAttributes,attribute_set_types=[base,wpo,subsurface])
  connect(old,old_out,setnode,'')
  connect(pigment,'',setnode,input_pin(setnode,'BaseColor'));connect(add,'',setnode,input_pin(setnode,'WorldPositionOffset'));connect(transmission,'',setnode,input_pin(setnode,'SubsurfaceColor'))
  assert lib.connect_material_property(setnode,'',attrs)
 else:
  old=lib.get_material_property_input_node(mat,prop.MP_BASE_COLOR);assert old
  pigment=custom(mat,COLOR,[('Pigment',old,lib.get_material_property_input_node_output_name(mat,prop.MP_BASE_COLOR))])
  assert lib.connect_material_property(pigment,'',prop.MP_BASE_COLOR)
  transmission=custom(mat,'return saturate(Pigment*.65);',[('Pigment',pigment,'')])
  assert lib.connect_material_property(transmission,'',prop.MP_SUBSURFACE_COLOR)
  oldmotion=lib.get_material_property_input_node(mat,prop.MP_WORLD_POSITION_OFFSET)
  if oldmotion:
   add=node(mat,u.MaterialExpressionAdd)
   connect(oldmotion,lib.get_material_property_input_node_output_name(mat,prop.MP_WORLD_POSITION_OFFSET),add,'A');connect(motion,'',add,'B');motion=add
  assert lib.connect_material_property(motion,'',prop.MP_WORLD_POSITION_OFFSET)
 mat.set_editor_property('two_sided',True)
 mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
 mat.set_editor_property('max_world_position_offset_displacement',45.)
 usage=u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
 if not lib.has_material_usage(mat,usage):lib.set_base_material_usage(mat,usage,True)
 assert lib.has_material_usage(mat,usage)
 errors=lib.recompile_material(mat);assert not errors,errors
 assert assets.save_loaded_asset(mat,False)
rows=[]
for name,source,kind in [
 ('Grass','/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque',1.),
 ('Fern','/Game/Foundry/Scans/Fern/fern_02_2k/Materials/fern_02',2.),
 ('Flower','/Game/Foundry/Scans/Flower/dandelion_01_2k/Materials/dandelion_01',3.)]:
 src=u.load_asset(source);assert isinstance(src,u.MaterialInstanceConstant)
 before=effective_surface(src,lib);chain=[];base=src
 while isinstance(base,u.MaterialInstanceConstant):
  chain.append(base);base=base.get_editor_property('parent')
 assert isinstance(base,u.Material),source
 master=tools.duplicate_asset('M_Living'+name,folder,base);assert isinstance(master,u.Material) and master!=base
 source_graph(master,base,kind)
 parent=master
 for i,item in enumerate(reversed(chain)):
  target='MI_Living'+name if i==len(chain)-1 else 'MI_Living'+name+'_Parent'+str(i)
  derived=tools.duplicate_asset(target,folder,item);assert derived and derived!=item
  lib.set_material_instance_parent(derived,parent)
  props=derived.get_editor_property('base_property_overrides');props.set_editor_property('override_shading_model',True);props.set_editor_property('shading_model',u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE);derived.set_editor_property('base_property_overrides',props);lib.update_material_instance(derived)
  usage=u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
  if not lib.has_material_usage(derived,usage):lib.set_material_usage_override(derived,usage,True,True)
  assert lib.has_material_usage(derived,usage)
  assert assets.save_loaded_asset(derived,False);parent=derived
 after=effective_surface(parent,lib)
 assert all(after[k][n]==v for k,params in before.items() for n,v in params.items()),source
 assert parent.get_editor_property('parent') and lib.has_material_usage(parent,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
 rows.append({'source':source,'derived':parent.get_path_name(),'source_master':base.get_path_name(),'derived_master':master.get_path_name(),'effective_source_surface_preserved':True,'wind_bound_cm':45.,'pigment_response':'source-linear restrained chroma and leaf response','transmission':'two-sided foliage from real source pigment'})
 u.log('LANTERN_LIVING_GROUND_AUTHOR role='+name+' source_graph_retained=1 wind_connected=1')
intact()
files=[{'package':p.relative_to(root).as_posix(),'bytes':p.stat().st_size,'sha256':sha(p)} for p in sorted((root/'Content/Foundry/RuntimeFoliage/LivingGround').glob('*.uasset'))]
(root/'Saved/LivingGroundAuthor.json').write_text(json.dumps({'source_receipt':sha(receipt),'rows':rows,'files':files},indent=2))
u.log('LANTERN_LIVING_GROUND_AUTHOR COMPLETE roles=3')
