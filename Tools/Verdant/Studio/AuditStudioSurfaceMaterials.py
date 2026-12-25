"""Read-only native current Studio canopy material audit, no asset export/save.

Admit an independently staged D project only; root must seal the real current
clone manifest and copy its exact required package dependency closure first.
The native result is a typed source/instance audit, not a rendered pixel claim.
"""
import hashlib,json,os,re,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Lantern'))
from GrassDurable import base_snapshot,effective_surface
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\WildwoodStudioSurfaceReadbackAudit')
assert os.environ.get('UNWRITTEN_STUDIO_SURFACE_READBACK_AUDIT')=='1'
folder=root/'Saved/StudioSurfaceReadback'; adm=folder/'admission.json'; out=folder/'actual-materials.json'
assert adm.is_file() and not out.exists()
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
seal=sha(adm);a=json.loads(adm.read_bytes())
assert a['read_only'] is True and a['publication_authority'] is False and re.fullmatch('[0-9a-f]{40}',a['source_commit'])
manifest=folder/'studio-clone-content.json';plan_sha=sha(manifest)
assert plan_sha==a['clone_manifest_sha256'] and re.fullmatch('[0-9a-f]{64}',plan_sha)
rows=json.loads(manifest.read_bytes())['files']; ledger={x['path']:x for x in rows};assert len(ledger)==len(rows)
checked={};lib=u.MaterialEditingLibrary

def package(obj):return obj.get_path_name().split('.',1)[0]
def check(obj):
    name=package(obj);assert name.startswith('/Game/'),('nonprivate dependency',name)
    rel='Content/'+name.removeprefix('/Game/')+'.uasset'; p=(root/rel).resolve();assert p.is_relative_to(root/'Content') and p.is_file(),name
    row=ledger[rel];identity={'sha256':sha(p),'bytes':p.stat().st_size};assert all(row[k]==v for k,v in identity.items()),name
    checked[rel]=identity;return name

def primitive(value):
    if isinstance(value,u.LinearColor):return [value.r,value.g,value.b,value.a]
    if isinstance(value,(str,bool,int,float)) or value is None:return value
    if isinstance(value,u.Object):return check(value)
    return str(value)

def graph_attr(func):
    name=check(func); nodes=list(lib.get_material_function_expressions(func));result=[]
    for node in nodes:
        if not isinstance(node,u.MaterialExpressionSetMaterialAttributes):continue
        names=[str(x) for x in lib.get_material_expression_input_names(node)]
        links=list(lib.get_inputs_for_material_function_expression(func,node))
        outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(node)]
        assert len(names)==len(links)==len(outputs)
        result.append({n:{'connected':v is not None,'node':v.get_class().get_name() if v else None,'output':o} for n,v,o in zip(names,links,outputs)})
    assert result,('missing material attribute graph',name)
    return result

def material_info(mat):
    name=check(mat);assert isinstance(mat,u.MaterialInstanceConstant),name
    chain=[];m=mat
    while isinstance(m,u.MaterialInstanceConstant):
        chain.append({'path':check(m),'base_property_overrides':base_snapshot(m)});m=m.get_editor_property('parent');assert m
    assert isinstance(m,u.Material);master=check(m)
    # From-material-expression model may select different model per pixel;
    # never infer actual foliage shading from master name or raw enum alone.
    base={key:primitive(m.get_editor_property(key)) for key in ('blend_mode','shading_model','two_sided','opacity_mask_clip_value')}
    values=effective_surface(mat,lib);assert values['texture'] and values['static_switch'],name
    textures={}
    for key,ref in values['texture'].items():
        if not ref:continue
        tex=u.load_asset(ref);assert isinstance(tex,u.Texture),ref
        check(tex)
        row={k:primitive(tex.get_editor_property(k)) for k in ('srgb','compression_settings','virtual_texture_streaming','lod_group')}
        if isinstance(tex,u.Texture2D):row['native_size']=[tex.blueprint_get_size_x(),tex.blueprint_get_size_y()]
        textures[key]=row
    return {'parent_chain':chain,'master':master,'master_raw':base,'effective_parameters':values,'textures':textures}

assemblies={};materials={};graphs={}
for species in ('Norway_Spruce','European_Aspen'):
    for variant in 'ABCD':
        token=f'Tree_{species}'; path=f'/Game/Megaplant_Library/{token}/{token}_01/{token}_01_{variant}'
        mesh=u.load_asset(path);assert isinstance(mesh,u.SkeletalMesh),path
        source=check(mesh); slots=[]
        for index,slot in enumerate(mesh.get_editor_property('materials')):
            material=slot.material_interface;assert material,(source,index)
            p=check(material);slots.append({'index':index,'slot_name':str(slot.get_editor_property('material_slot_name')),'material':p})
            if p not in materials:materials[p]=material_info(material)
        assert slots;assemblies[source]=slots
assert len(assemblies)==8
for fn in ('MF_TwoSided_Leaves','MF_DefaultLit_Trunk'):
    path='/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MaterialFunctions/'+fn
    func=u.load_asset(path);assert isinstance(func,u.MaterialFunction),path
    graphs[path]=graph_attr(func)
for rel,row in checked.items():
    p=root/rel;assert sha(p)==row['sha256'] and p.stat().st_size==row['bytes'],rel
assert sha(adm)==seal and sha(manifest)==plan_sha
result={'status':'MEASURED_READ_ONLY_CURRENT_SURFACE_MATERIALS','source_commit':a['source_commit'],'admission_sha256':seal,'clone_manifest_sha256':plan_sha,'assemblies':assemblies,'material_instances':materials,'source_function_attributes':graphs,'checked_packages':checked,'source_unchanged':True,'rendered_pixel_qualified':False,'release_eligible':False,'publication_authority':False}
with out.open('x',encoding='utf8') as file:json.dump(result,file,indent=2)
u.log(f'STUDIO_SURFACE_AUDIT assemblies={len(assemblies)} materials={len(materials)} packages={len(checked)} rendered_pixels=0 release=0')
