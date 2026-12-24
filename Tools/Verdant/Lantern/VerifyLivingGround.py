"""Independent fresh editor proof for the actual derived scan material graphs."""
import hashlib,json,os,sys
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\LanternLivingGroundStudy')
sys.path.insert(0,str(Path(r'D:\UnwrittenLands\LanternLivingGround\Tools\Verdant\Lantern')))
from LivingGroundWind import WIND,COLOR
from GrassDurable import effective_surface,effective_base
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
receipt=root/'Saved/LanternPrivate/receipt.json'
author=root/'Saved/LivingGroundAuthor.json';data=json.loads(author.read_text())
assert sha(receipt)==data['source_receipt']=='002a28766da8cb875a6144054f5359fd85c38e5b30142c769339f4514925e11e'
for r in data['files']:
 p=root/r['package'];assert p.stat().st_size==r['bytes'] and sha(p)==r['sha256']
lib=u.MaterialEditingLibrary
proof=[]
for r in data['rows']:
 original=u.load_asset(r['source']);derived=u.load_asset(r['derived']);master=u.load_asset(r['derived_master'])
 assert isinstance(derived,u.MaterialInstanceConstant) and isinstance(master,u.Material)
 before=effective_surface(original,lib);after=effective_surface(derived,lib)
 assert all(after[k][n]==v for k,params in before.items() for n,v in params.items())
 root_pin=u.MaterialProperty.MP_MATERIAL_ATTRIBUTES if master.get_editor_property('use_material_attributes') else u.MaterialProperty.MP_WORLD_POSITION_OFFSET
 root_node=lib.get_material_property_input_node(master,root_pin);assert root_node
 # Traverse actual connected nodes, not an unbound custom-expression listing.
 seen=set();codes=[]
 def walk(x):
  if not x or x.get_path_name() in seen:return
  seen.add(x.get_path_name())
  if isinstance(x,u.MaterialExpressionCustom):codes.append(x.get_editor_property('code').replace('\r',''))
  for y in lib.get_inputs_for_material_expression(master,x):walk(y)
 walk(root_node)
 if root_pin==u.MaterialProperty.MP_WORLD_POSITION_OFFSET:walk(lib.get_material_property_input_node(master,u.MaterialProperty.MP_BASE_COLOR))
 assert WIND in codes and COLOR in codes and master.get_editor_property('max_world_position_offset_displacement')==45.
 assert lib.has_material_usage(derived,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
 assert effective_base(derived,'shading_model',u)==u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE
 proof.append({'source':r['source'],'derived':r['derived'],'actual_connected_wind':True,'actual_connected_color':True,'source_texture_parameters_preserved':True})
 u.log('LANTERN_LIVING_GROUND_FRESH '+r['derived'])
(root/'Saved/LivingGroundFresh.json').write_text(json.dumps({'author_sha256':sha(author),'rows':proof},indent=2))
u.log('LANTERN_LIVING_GROUND_FRESH COMPLETE roles=3')
