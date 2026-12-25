"""Private native read-only actual ground scan/derivative graph audit.

A declared two-sided model is not proof of its stored subsurface output.
No asset save/compile, parameter write, or renderer change is permitted.
"""
import hashlib,json,os,re,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Lantern'))
from GrassDurable import base_snapshot,effective_base,effective_surface
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\WildwoodStudioGroundTransmissionAudit')
assert os.environ.get('UNWRITTEN_STUDIO_GROUND_TRANSMISSION_AUDIT')=='1'
folder=root/'Saved/StudioGroundTransmission'; adm=folder/'admission.json'; out=folder/'actual.json'
assert adm.is_file() and not out.exists()
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
seal=sha(adm); a=json.loads(adm.read_bytes())
assert a['read_only'] and not a['publication_authority'] and re.fullmatch('[0-9a-f]{40}',a['source_commit'])
manifest=folder/'selected-content.json'; assert sha(manifest)==a['selected_content_sha256']
ledger={r['path']:r for r in json.loads(manifest.read_bytes())['files']}
assert ledger
lib=u.MaterialEditingLibrary
checked={}
def package(obj):
    name=obj.get_path_name().split('.',1)[0]
    if name.startswith('/InterchangeAssets/gltf/'):return name # actual installed plugin reference, not private scan
    assert name.startswith('/Game/'),name
    rel='Content/'+name.removeprefix('/Game/')+'.uasset';p=(root/rel).resolve()
    row=ledger[rel];assert p.is_relative_to(root/'Content') and p.stat().st_size==row['bytes'] and sha(p)==row['sha256'],rel
    checked[rel]=row;return name
def info(mat):
    assert isinstance(mat,u.MaterialInstanceConstant)
    chain=[];m=mat
    while isinstance(m,u.MaterialInstanceConstant):
        chain.append({'path':package(m),'overrides':base_snapshot(m)});m=m.get_editor_property('parent');assert m
    assert isinstance(m,u.Material)
    master=package(m); params=effective_surface(mat,lib); tex={}
    for n,path in params['texture'].items():
        if not path:continue
        t=u.load_asset(path);assert isinstance(t,u.Texture);package(t)
        tex[n]={'path':path,'srgb':bool(t.get_editor_property('srgb')),'compression':str(t.get_editor_property('compression_settings'))}
        if isinstance(t,u.Texture2D):tex[n]['size']=[t.blueprint_get_size_x(),t.blueprint_get_size_y()]
    attr=bool(m.get_editor_property('use_material_attributes'))
    roots={}
    for name,prop in [('attributes',u.MaterialProperty.MP_MATERIAL_ATTRIBUTES),('base_color',u.MaterialProperty.MP_BASE_COLOR),('sss',u.MaterialProperty.MP_SUBSURFACE_COLOR),('roughness',u.MaterialProperty.MP_ROUGHNESS),('normal',u.MaterialProperty.MP_NORMAL),('opacity',u.MaterialProperty.MP_OPACITY),('opacity_mask',u.MaterialProperty.MP_OPACITY_MASK),('wpo',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)]:
        n=lib.get_material_property_input_node(m,prop)
        roots[name]={'node':n.get_path_name() if n else None,'output':str(lib.get_material_property_input_node_output_name(m,prop)) if n else None}
    graph={}
    def visit(n):
        if not n or n.get_path_name() in graph:return
        k=n.get_path_name(); row={'class':n.get_class().get_name()};graph[k]=row
        if isinstance(n,u.MaterialExpressionCustom):row['code']=n.get_editor_property('code').replace('\r','')
        if isinstance(n,u.MaterialExpressionSetMaterialAttributes):row['attribute_guids']=[str(x) for x in n.get_editor_property('attribute_set_types')]
        names=[str(x) for x in lib.get_material_expression_input_names(n)]
        linked=list(lib.get_inputs_for_material_expression(m,n))
        outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(n)]
        row.update(input_names=names,linked_nodes=[x.get_path_name() if x else None for x in linked],linked_outputs=outputs)
        # Do not infer pin mapping if Unreal returns a connected-only array.
        if len(names)==len(linked)==len(outputs):row['exact_named_links']={name:{'node':x.get_path_name() if x else None,'output':o} for name,x,o in zip(names,linked,outputs)}
        for x in linked:visit(x)
    for name,prop in [('attributes',u.MaterialProperty.MP_MATERIAL_ATTRIBUTES),('base',u.MaterialProperty.MP_BASE_COLOR),('sss',u.MaterialProperty.MP_SUBSURFACE_COLOR),('wpo',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)]:
        visit(lib.get_material_property_input_node(m,prop))
    return {'path':package(mat),'parent_chain':chain,'master':master,'master_attributes':attr,
            'master_raw':{k:str(m.get_editor_property(k)) for k in ('shading_model','blend_mode','two_sided','opacity_mask_clip_value','max_world_position_offset_displacement')},
            'effective':{k:str(effective_base(mat,k,u)) for k in ('shading_model','blend_mode','two_sided','opacity_mask_clip_value')},
            'effective_parameters':params,'textures':tex,'roots':roots,'reachable_graph':graph}
roles={}
specs={'Grass':'/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque','Fern':'/Game/Foundry/Scans/Fern/fern_02_2k/Materials/fern_02','Flower':'/Game/Foundry/Scans/Flower/dandelion_01_2k/Materials/dandelion_01'}
for role,path in specs.items():
    original=info(u.load_asset(path)); derived=info(u.load_asset('/Game/Foundry/RuntimeFoliage/LivingGround/MI_Living'+role))
    # The original declared inputs and their actual derived connections are independently reported.
    same=all(derived['effective_parameters'][kind].get(n)==v for kind,params in original['effective_parameters'].items() for n,v in params.items())
    codes=[n.get('code','') for n in derived['reachable_graph'].values()]
    roles[role]={'original':original,'derived':derived,'source_parameters_preserved':same,
                 'actual_reachable_transmission_expression':any('return saturate(Pigment*.65);' in code for code in codes),
                 'separate_transmission_texture_claim':False}
assert sha(adm)==seal and sha(manifest)==a['selected_content_sha256']
for rel,row in ledger.items():
    p=root/rel;assert p.is_file() and p.stat().st_size==row['bytes'] and sha(p)==row['sha256'],rel
result={'status':'MEASURED_READ_ONLY_GROUND_TRANSMISSION_GRAPH','source_commit':a['source_commit'],'admission_sha256':seal,'selected_content_sha256':sha(manifest),'roles':roles,'checked_packages':checked,'source_unchanged':True,'pixel_qualified':False,'release_eligible':False,'publication_authority':False}
with out.open('x',encoding='utf8') as file:json.dump(result,file,indent=2)
u.log(f'STUDIO_GROUND_TRANSMISSION_AUDIT COMPLETE roles={len(roles)} packages={len(checked)} pixels=0 release=0')
