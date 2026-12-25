"""Private same-pigment transmission control author/fresh verification. Never writes original packages."""
import hashlib,json,os,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Lantern'))
from GrassDurable import effective_surface,effective_base,base_snapshot
R=Path(r'D:\UnwrittenLands\WildwoodStudioGroundTransmissionDerivative')
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==R and os.environ.get('UNWRITTEN_STUDIO_SSS_DERIVATIVE') in ('author','fresh')
phase=os.environ['UNWRITTEN_STUDIO_SSS_DERIVATIVE'];d=root/'Saved/StudioSSSDerivative';manifest=d/'selected-content.json';admission=d/'admission.json'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
a=json.loads(admission.read_bytes());assert a['selected_content_sha256']==sha(manifest) and not a['publication_authority']
ledger=json.loads(manifest.read_bytes())['files'];sink=root/'Content/Foundry/StudioSSSDerivative'
folder='/Game/Foundry/StudioSSSDerivative';lib=u.MaterialEditingLibrary;assets=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
P=u.MaterialProperty
def intact():
 for row in ledger:
  p=root/row['path'];assert p.resolve()==p and p.stat().st_size==row['bytes'] and sha(p)==row['sha256'],row['path']
def chain(obj):
 nodes=[]
 while isinstance(obj,u.MaterialInstanceConstant):
  nodes.append(obj);obj=obj.get_editor_property('parent');assert obj
 assert isinstance(obj,u.Material)
 return obj,nodes
def inputs(mat,prop):
 n=lib.get_material_property_input_node(mat,prop)
 return n,str(lib.get_material_property_input_node_output_name(mat,prop)) if n else None
def actual_surface(mi):
 return {k:str(effective_base(mi,k,u)) for k in ('shading_model','blend_mode','two_sided','opacity_mask_clip_value')}
props=(P.MP_BASE_COLOR,P.MP_ROUGHNESS,P.MP_NORMAL,P.MP_OPACITY,P.MP_OPACITY_MASK,P.MP_WORLD_POSITION_OFFSET,P.MP_METALLIC,P.MP_SPECULAR,P.MP_AMBIENT_OCCLUSION,P.MP_EMISSIVE_COLOR)
def root_signature(mat):
 return [[str(p),n.get_name() if n else None,o] for p in props for n,o in [inputs(mat,p)]]
def check(original,derived,role,arm):
 m,c=chain(original);q,t=chain(derived);assert m!=q and len(c)==len(t)
 assert not m.get_editor_property('use_material_attributes') and not q.get_editor_property('use_material_attributes')
 assert root_signature(m)==root_signature(q),role
 for k in ('shading_model','blend_mode','two_sided','opacity_mask_clip_value','max_world_position_offset_displacement'):
  assert str(m.get_editor_property(k))==str(q.get_editor_property(k)),k
 assert actual_surface(original)==actual_surface(derived)
 assert effective_surface(original,lib)==effective_surface(derived,lib),role
 assert all(base_snapshot(x)==base_snapshot(y) for x,y in zip(c,t)),role
 pigment,out=inputs(q,P.MP_BASE_COLOR);sss,_=inputs(q,P.MP_SUBSURFACE_COLOR)
 assert isinstance(sss,u.MaterialExpressionMultiply)
 connected=list(lib.get_inputs_for_material_expression(q,sss));pins=list(lib.get_material_expression_input_names(sss));names=list(lib.get_input_node_output_names_for_material_expression(sss))
 assert len(connected)==len(pins)==len(names)==2 and str(pins[0])=='A' and str(pins[1])=='B' and connected[0]==pigment and str(names[0])==out
 assert isinstance(connected[1],u.MaterialExpressionConstant)
 expect=.65 if arm=='Positive' else 0.
 assert abs(connected[1].get_editor_property('r')-expect)<1e-6
 assert lib.has_material_usage(derived,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
 return {'original':original.get_path_name(),'derivative':derived.get_path_name(),'master':q.get_path_name(),'native_expression':'Multiply','same_pigment':True,'factor':expect,'unchanged_property_roots':root_signature(q),'effective_surface':actual_surface(derived),'effective_parameters_identical':True,'instance_override_chain_identical':True,'actual_wpo_bound_cm':float(q.get_editor_property('max_world_position_offset_displacement'))}
def author(original,role,arm):
 original_master,original_chain=chain(original)
 master=tools.duplicate_asset('M_'+role+arm,folder,original_master);assert isinstance(master,u.Material) and master!=original_master
 old,_=inputs(master,P.MP_SUBSURFACE_COLOR);assert isinstance(old,u.MaterialExpressionCustom) and 'return saturate(Pigment*.65);' in old.get_editor_property('code')
 pigment,out=inputs(master,P.MP_BASE_COLOR);assert isinstance(pigment,u.MaterialExpressionCustom)
 scale=lib.create_material_expression(master,u.MaterialExpressionConstant);scale.set_editor_property('r',.65 if arm=='Positive' else 0.)
 mul=lib.create_material_expression(master,u.MaterialExpressionMultiply)
 assert lib.connect_material_expressions(pigment,out,mul,'A') and lib.connect_material_expressions(scale,'',mul,'B')
 assert lib.connect_material_property(mul,'',P.MP_SUBSURFACE_COLOR)
 assert not lib.recompile_material(master)
 assert assets.save_loaded_asset(master,False)
 parent=master
 for i,src in enumerate(reversed(original_chain)):
  name='MI_'+role+arm if i==len(original_chain)-1 else 'MI_'+role+arm+'_Parent'+str(i)
  child=tools.duplicate_asset(name,folder,src);assert isinstance(child,u.MaterialInstanceConstant) and child!=src
  lib.set_material_instance_parent(child,parent);lib.update_material_instance(child)
  assert assets.save_loaded_asset(child,False);parent=child
 return parent
intact()
if phase=='author':
 assert not sink.exists();assets.make_directory(folder)
else:
 authored=json.loads((d/'author.json').read_bytes());assert authored['phase']=='author'
 before=authored['files'];assert {x['path'] for x in before}=={p.relative_to(root).as_posix() for p in sink.rglob('*') if p.is_file()}
 for row in before:assert sha(root/row['path'])==row['sha256']
out={}
for role in ('Grass','Fern'):
 original=u.load_asset('/Game/Foundry/RuntimeFoliage/LivingGround/MI_Living'+role);assert isinstance(original,u.MaterialInstanceConstant)
 for arm in ('Positive','Negative'):
  derived=author(original,role,arm) if phase=='author' else u.load_asset(folder+'/MI_'+role+arm)
  assert isinstance(derived,u.MaterialInstanceConstant)
  out[role+arm]=check(original,derived,role,arm)
files=[{'path':p.relative_to(root).as_posix(),'bytes':p.stat().st_size,'sha256':sha(p)} for p in sorted(sink.rglob('*')) if p.is_file()]
assert len(files)==12 and all(p['path'].endswith('.uasset') for p in files)
if phase=='fresh':
 assert before==files, {'package_ledger_mismatch':True}
 expected=authored['controls'];assert set(expected)==set(out), {'expected_controls':sorted(expected),'actual_controls':sorted(out)}
 differences={k:{field:{'expected':expected[k].get(field),'actual':out[k].get(field)} for field in sorted(set(expected[k])|set(out[k])) if expected[k].get(field)!=out[k].get(field)} for k in out}
 assert not any(differences.values()), differences
 assert out==expected
intact()
with (d/(phase+'.json')).open('x',encoding='utf8') as f:json.dump({'phase':phase,'controls':out,'files':files,'source_unchanged':True,'publication_authority':False,'release_eligible':False,'rendered_pixels_qualified':False},f,indent=2)
u.log('STUDIO_SSS_DERIVATIVE COMPLETE phase='+phase+' controls=4 packages=12 pixels=0 release=0')
