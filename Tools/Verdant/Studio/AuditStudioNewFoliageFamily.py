"""Native read-only family audit. Run only in exact sealed isolated D project.
Source inventory is not a rendered shading-model, wind, or release qualification.
"""
import json,os,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from FoliageFamilyAdmission import sha,require,asset,plan,manifest,validate_slot_roles
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Lantern'))
from GrassDurable import base_snapshot,effective_surface,effective_base
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
require(os.environ.get('UNWRITTEN_STUDIO_NEW_FOLIAGE_AUDIT')=='1','Explicit native source inventory scope')
folder=root/'Saved/StudioNewFoliageAudit';admission=folder/'admission.json';selected=folder/'selected-content.json';out=folder/'actual-source-inventory.json'
require(admission.is_file() and selected.is_file() and not out.exists(),'Fresh private actual inventory only')
admission_sha=sha(admission);selected_sha=sha(selected);a=json.loads(admission.read_bytes());families=plan(a,root,selected_sha);ledger=manifest(root,json.loads(selected.read_bytes())['files'])
lib=u.MaterialEditingLibrary;ea=u.EditorAssetLibrary;checked={};external={}
def package(obj):
    name=obj.get_path_name().split('.',1)[0]
    if not name.startswith('/Game/'):
        row=a.get('external_packages',{})[name];p=Path(row['path']);require(p.is_absolute() and p.is_file() and p.suffix=='.uasset' and p.resolve()==p and sha(p)==row['sha256'],'Exact installed dependency '+name);external[name]=row;return name
    rel='Content/'+name.removeprefix('/Game/')+'.uasset';require(rel in ledger,'Missing exact staged dependency '+name);checked[rel]=ledger[rel];return name

def primitive(v):
    if isinstance(v,u.LinearColor):return [v.r,v.g,v.b,v.a]
    return v if isinstance(v,(str,int,float,bool)) or v is None else str(v)

textures={};graphs={};materials={}
def texture(t):
    name=package(t)
    if name not in textures:
        row={k:primitive(t.get_editor_property(k)) for k in ('srgb','compression_settings','virtual_texture_streaming','lod_group')}
        if isinstance(t,u.Texture2D):
            tags={str(k):str(v) for k,v in ea.get_tag_values(name).items()}
            row.update(filter=str(t.get_editor_property('filter')),address_x=str(t.get_editor_property('address_x')),address_y=str(t.get_editor_property('address_y')),mip_gen_settings=str(t.get_editor_property('mip_gen_settings')),imported_dimensions_registry=tags.get('Dimensions'),registry_format=tags.get('Format'),platform_size_cold=[t.blueprint_get_size_x(),t.blueprint_get_size_y()],resident_pixels_verified=False)
        textures[name]=row
    return name

def function_graph(f):
    name=package(f)
    if name in graphs:return name
    entry={'actual_class':f.get_class().get_name(),'graph_supported':isinstance(f,u.MaterialFunction),'nodes':[]}
    graphs[name]=entry # mark before nested traversal; an interface instance is not a raw function graph
    if not entry['graph_supported']:return name
    for node in lib.get_material_function_expressions(f):
        row={'node':node.get_path_name(),'class':node.get_class().get_name()};entry['nodes'].append(row)
        names=[str(n) for n in lib.get_material_expression_input_names(node)];linked=list(lib.get_inputs_for_material_function_expression(f,node));outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(node)]
        row.update(input_names=names,linked_nodes=[x.get_path_name() if x else None for x in linked],linked_outputs=outputs,exact_named_links=(len(names)==len(linked)==len(outputs)))
        expression_details(node,row)
    return name

def expression_details(node,row):
    # Read raw expression parameters and direction/time wiring before deriving
    # a wind interface. Unknown properties stay unavailable, never defaults.
    properties={}
    for field in ('parameter_name','default_value','input_name','output_name','collection','desc',
                  'const_a','const_b','const_alpha','coordinate_index','sampler_type','period','ignore_pause','override_period',
                  'r','g','b','a','constant','const_coordinate'):
        try:value=node.get_editor_property(field)
        except Exception:continue
        properties[field]=value.get_path_name() if isinstance(value,u.Object) else primitive(value)
    row['actual_expression_properties']=properties
    if isinstance(node,u.MaterialExpressionCollectionParameter):
        col=node.get_editor_property('collection')
        if col:
            row['collection']=package(col)
            row['collection_scalar_defaults']={str(n):float(col.get_scalar_parameter_default_value(n)) for n in col.get_scalar_parameter_names()}
            row['collection_vector_defaults']={str(n):primitive(col.get_vector_parameter_default_value(n)) for n in col.get_vector_parameter_names()}
    if isinstance(node,u.MaterialExpressionCustom):row['custom_code']=node.get_editor_property('code').replace('\r','')
    if isinstance(node,u.MaterialExpressionTextureSample):
        t=node.get_editor_property('texture')
        if t:row['texture']=texture(t)
    if isinstance(node,u.MaterialExpressionMaterialFunctionCall):
        f=node.get_editor_property('material_function')
        if f:row['function']=function_graph(f)
    if isinstance(node,u.MaterialExpressionSetMaterialAttributes):row['attribute_guids']=[str(x) for x in node.get_editor_property('attribute_set_types')]

def material(m):
    name=package(m)
    if name in materials:return name
    source=m;chain=[]
    while isinstance(m,u.MaterialInstanceConstant):
        chain.append({'path':package(m),'overrides':base_snapshot(m)});m=m.get_editor_property('parent');require(bool(m),'Actual material parent')
    require(isinstance(m,u.Material),'Actual native master material');master=package(m)
    params=effective_surface(source,lib) if isinstance(source,u.MaterialInstanceConstant) else None
    if params:
        for ref in params['texture'].values():
            if ref:
                t=u.load_asset(ref);require(isinstance(t,u.Texture),'Actual native texture '+ref);texture(t)
    keys=('shading_model','blend_mode','two_sided','opacity_mask_clip_value','max_world_position_offset_displacement')
    raw={k:primitive(m.get_editor_property(k)) for k in keys};effective={k:primitive(effective_base(source,k,u)) if isinstance(source,u.MaterialInstanceConstant) else raw[k] for k in keys}
    roots={};nodes={}
    def visit(node):
        if not node or node.get_path_name() in nodes:return
        k=node.get_path_name();row={'class':node.get_class().get_name()};nodes[k]=row
        names=[str(n) for n in lib.get_material_expression_input_names(node)];linked=list(lib.get_inputs_for_material_expression(m,node));outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(node)]
        row.update(input_names=names,linked_nodes=[x.get_path_name() if x else None for x in linked],linked_outputs=outputs,exact_named_links=(len(names)==len(linked)==len(outputs)));expression_details(node,row)
        for x in linked:visit(x)
    for key,prop in [('attributes',u.MaterialProperty.MP_MATERIAL_ATTRIBUTES),('base_color',u.MaterialProperty.MP_BASE_COLOR),('sss',u.MaterialProperty.MP_SUBSURFACE_COLOR),('roughness',u.MaterialProperty.MP_ROUGHNESS),('normal',u.MaterialProperty.MP_NORMAL),('opacity',u.MaterialProperty.MP_OPACITY),('opacity_mask',u.MaterialProperty.MP_OPACITY_MASK),('wpo',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)]:
        node=lib.get_material_property_input_node(m,prop);roots[key]={'node':node.get_path_name() if node else None,'output':str(lib.get_material_property_input_node_output_name(m,prop)) if node else None};visit(node)
    materials[name]={'master':master,'parent_chain':chain,'master_attributes':bool(m.get_editor_property('use_material_attributes')),'raw':raw,'effective':effective,'actual_usage':{k:bool(m.get_editor_property(k)) for k in ('used_with_instanced_static_meshes','used_with_skeletal_mesh','used_with_nanite')},'instance_parameters':params,'roots':roots,'nodes':nodes,'actual_rendered_shading_model_verified':False,'actual_wind_verified':False}
    return name

mesh_rows=[]
for family in families:
    for target in family['meshes']:
        m=u.load_asset(target['object']);klass=u.SkeletalMesh if target['class']=='SkeletalMesh' else u.StaticMesh;require(isinstance(m,klass) and m.get_path_name()==target['object'],'Actual exact mesh class/object');name=package(m)
        slots=[];skeletal=isinstance(m,u.SkeletalMesh);property_name='materials' if skeletal else 'static_materials'
        for index,slot in enumerate(m.get_editor_property(property_name)):
            mat=slot.material_interface;require(bool(mat),'Actual native slot material');slots.append({'index':index,'slot_name':str(slot.get_editor_property('material_slot_name')),'material':material(mat)})
        roles=validate_slot_roles(target['roles'],slots)
        for slot in slots:slot['role']=roles[slot['slot_name']]
        bounds=m.get_bounds();origin=bounds.origin;extent=bounds.box_extent
        row={'family':family['family'],'claimed_mechanism':family['mechanism'],'mesh':name,'object':m.get_path_name(),'actual_class':target['class'],'bounds_cm':{'origin':[origin.x,origin.y,origin.z],'extent':[extent.x,extent.y,extent.z]},'slots':slots,'role_complete':all(x['role']!='unknown' for x in slots),'wind_qualified':False,'rendered_qualified':False}
        if skeletal:
            skeleton=m.get_editor_property('skeleton');require(bool(skeleton),'Actual skeletal source skeleton');row['skeleton']=package(skeleton)
        mesh_rows.append(row)
# Reverify entire staged closure, not only material traversal, including sidecars.
require(manifest(root,json.loads(selected.read_bytes())['files'])==ledger and sha(admission)==admission_sha and sha(selected)==selected_sha,'Actual staged originals and admission unchanged')
for name,row in external.items():require(sha(Path(row['path']))==row['sha256'],'Actual installed dependency unchanged '+name)
result={'status':'MEASURED_READ_ONLY_NEW_FOLIAGE_FAMILY_SOURCE_INVENTORY','source_commit':a['source_commit'],'admission_sha256':admission_sha,'manifest_sha256':selected_sha,'meshes':mesh_rows,'materials':materials,'textures':textures,'material_function_graphs':graphs,'checked_packages':checked,'external_packages':external,'staged_originals_unchanged':True,'shader_pixels_verified':False,'actual_wind_verified':False,'release_eligible':False,'publication_authority':False}
with out.open('x',encoding='utf8') as f:json.dump(result,f,indent=2)
u.log(f'STUDIO_NEW_FOLIAGE_SOURCE_INVENTORY meshes={len(mesh_rows)} materials={len(materials)} texture_objects={len(textures)} actual_pixels=0 actual_wind=0 release=0')
