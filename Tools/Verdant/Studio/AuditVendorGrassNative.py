"""Private stage, read-only native metadata and dependency audit of acquired grass.
No guessed vendor package paths, no mesh changes, no asset save, no vendor demo launch.
Actual root geometry, rendered pigment, wind and performance remain separate.
"""
import hashlib,json,os,re,math
from pathlib import Path
import unreal as u
ROOT=Path(r'D:\UnwrittenLands')
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.parent==ROOT and root.name.startswith('StudioVendorGrassInventory-') and os.environ.get('UNWRITTEN_VENDOR_GRASS_INVENTORY')=='1'
folder=root/'Saved/StudioVendorGrassInventory';admission=folder/'admission.json';manifest=folder/'private-content.json';out=folder/'actual-native-inventory.json'
assert admission.is_file() and manifest.is_file() and not out.exists()
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
seal=sha(admission);a=json.loads(admission.read_bytes());msha=sha(manifest)
assert a['status']=='REVIEWED_PRIVATE_VENDOR_GRASS_INVENTORY' and a['read_only'] is True and not a['publication_authority'] and a['content_manifest_sha256']==msha and re.fullmatch('[a-f0-9]{40}',a['source_commit'])
assert a['vendor'] in ('Cloviren','ProjectNature','OtherReviewed') and a['source_listing_url'].startswith('https://www.fab.com/listings/')
mounts=a['vendor_mounts'];assert mounts and len(set(mounts))==len(mounts) and all(re.fullmatch(r'/Game/[A-Za-z0-9_/]+',p) and p!='/Game' and '..' not in p for p in mounts)
rows=json.loads(manifest.read_bytes())['files'];ledger={x['path']:x for x in rows};assert len(ledger)==len(rows) and ledger
def verify():
    for rel,row in ledger.items():
        p=root/rel
        assert p.resolve()==p and p.is_relative_to(root/'Content') and p.is_file() and p.suffix.lower() in ('.uasset','.umap','.uexp','.ubulk','.uptnl') and p.stat().st_size==row['bytes'] and sha(p)==row['sha256'],rel
verify()
reg=u.AssetRegistryHelpers.get_asset_registry();reg.scan_paths_synchronous(mounts,True)
opts=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem);assert editor
lib=u.MaterialEditingLibrary;meshes={};mats={};collections={};edges={};asset_index={}
def game_asset(path):
    package=str(path).split('.',1)[0];assert package.startswith('/Game/')
    rel='Content/'+package.removeprefix('/Game/')+'.uasset';maprel=rel.removesuffix('.uasset')+'.umap';assert rel in ledger or maprel in ledger,('unsealed package',package)
    return package
def primitive(v):
    if isinstance(v,u.LinearColor):return [float(v.r),float(v.g),float(v.b),float(v.a)]
    if isinstance(v,(int,float,bool,str)) or v is None:return v
    if isinstance(v,u.Object):return game_asset(v.get_path_name()) if v.get_path_name().startswith('/Game/') else str(v.get_path_name())
    return str(v)
def property_if(obj,name):
    try:return primitive(obj.get_editor_property(name))
    except Exception:return None
def material(mat):
    path=game_asset(mat.get_path_name());record=dict(path=mat.get_path_name(),chain=[],parameters={});parent=mat;seen=set()
    while isinstance(parent,u.MaterialInstanceConstant):
        pp=game_asset(parent.get_path_name());assert pp not in seen;seen.add(pp);record['chain'].append(pp);parent=parent.get_editor_property('parent');assert parent
    if isinstance(parent,u.Material):
        record['master']=game_asset(parent.get_path_name());record['raw_master']={k:property_if(parent,k) for k in ('blend_mode','shading_model','two_sided','opacity_mask_clip_value','use_material_attributes','max_world_position_offset_displacement')}
        roots={}
        for n,prop in [('attributes',u.MaterialProperty.MP_MATERIAL_ATTRIBUTES),('wpo',u.MaterialProperty.MP_WORLD_POSITION_OFFSET),('base',u.MaterialProperty.MP_BASE_COLOR),('normal',u.MaterialProperty.MP_NORMAL),('opacity_mask',u.MaterialProperty.MP_OPACITY_MASK),('sss',u.MaterialProperty.MP_SUBSURFACE_COLOR)]:
            node=lib.get_material_property_input_node(parent,prop);roots[n]=node.get_class().get_name() if node else None
        record['root_connections']=roots
    # Enumerate actual exposed names, not assumed vendor API. Parameter values
    # are read only from the actual instance, absent means unavailable.
    if isinstance(mat,u.MaterialInstanceConstant):
        kinds=[('scalar',lib.get_scalar_parameter_names,lib.get_material_instance_scalar_parameter_value),('vector',lib.get_vector_parameter_names,lib.get_material_instance_vector_parameter_value),('texture',lib.get_texture_parameter_names,lib.get_material_instance_texture_parameter_value),('switch',lib.get_static_switch_parameter_names,lib.get_material_instance_static_switch_parameter_value)]
        for typ,names,read in kinds:
            record['parameters'][typ]={str(n):primitive(read(mat,n)) for n in names(mat)}
    return path,record
native=[]
for mount in mounts:
    for data in reg.get_assets_by_path(u.Name(mount),recursive=True,include_only_on_disk_assets=True):
        path=game_asset(str(data.package_name));key=str(data.asset_class_path.asset_name)
        asset_index[path]=key
        if key=='StaticMesh':native.append(path)
assert len(set(native))==len(native) and native and len(native)<=a['maximum_inventory_meshes']
for path in sorted(native):
    asset=u.load_asset(path);assert isinstance(asset,u.StaticMesh)
    b=asset.get_bounds();e=b.box_extent;o=b.origin
    dim=[2*e.x,2*e.y,2*e.z];center=[o.x,o.y,o.z];assert all(math.isfinite(x) for x in dim+center) and all(x>0 for x in dim)
    nanite=editor.get_nanite_settings(asset);lods=[]
    for i in range(editor.get_lod_count(asset)):
        build=editor.get_lod_build_settings(asset,i)
        lods.append(dict(lod=i,triangles=asset.get_num_triangles(i),sections=asset.get_num_sections(i),uv_channels=editor.get_num_uv_channels(asset,i),full_uv=property_if(build,'use_full_precision_uvs'),high_tangent=property_if(build,'use_high_precision_tangent_basis')))
    assert lods and all(x['triangles']>0 for x in lods)
    slots=[]
    for i,slot in enumerate(asset.get_editor_property('static_materials')):
        mat=asset.get_material(i);assert mat
        mp,rec=material(mat);mats.setdefault(mp,rec);slots.append(dict(index=i,slot=str(slot.get_editor_property('material_slot_name')),material=mp))
    assert slots
    meshes[path]=dict(path=asset.get_path_name(),dimensions_cm=dim,authored_pivot_center_cm=center,bounds_min_z_cm=o.z-e.z,native_lods=lods,
       native_nanite=property_if(nanite,'enabled'),preserve_area=property_if(nanite,'preserve_area'),interpolate_uvs=property_if(nanite,'lerp_uvs'),cpu_access=property_if(asset,'allow_cpu_access'),
       simple_collision_count=editor.get_simple_collision_count(asset),convex_collision_count=editor.get_convex_collision_count(asset),collision_complexity=str(editor.get_collision_complexity(asset)),materials=slots,
       actual_decoded_root_roster=False,actual_projection_measured=False,actual_rendering_qualified=False)
# Exact native package dependency closure; unresolved plugin roots are reported,
# never omitted, or treated as private asset transfer permission.
queue=list(meshes);seen=set();external=set()
while queue:
    pack=queue.pop()
    if pack in seen:continue
    seen.add(pack);found=sorted(str(x) for x in reg.get_dependencies(u.Name(pack),opts) or []);edges[pack]=found
    for dep in found:
        if dep.startswith('/Game/'):game_asset(dep);queue.append(dep)
        else:external.add(dep)
    classes={str(x.asset_class_path.asset_name) for x in reg.get_assets_by_package_name(u.Name(pack),include_only_on_disk_assets=True)}
    if 'MaterialParameterCollection' in classes:
        obj=u.load_asset(pack);assert isinstance(obj,u.MaterialParameterCollection)
        collections[pack]=dict(scalar_names=[str(x) for x in obj.get_scalar_parameter_names()],vector_names=[str(x) for x in obj.get_vector_parameter_names()])
verify();assert sha(admission)==seal and sha(manifest)==msha
doc=dict(status='PRIVATE_VENDOR_GRASS_NATIVE_INVENTORY_PENDING_ROOT_AND_RENDER',vendor=a['vendor'],source_listing_url=a['source_listing_url'],source_commit=a['source_commit'],admission_sha256=seal,content_manifest_sha256=msha,actual_asset_classes=asset_index,meshes=meshes,materials=mats,material_parameter_collections=collections,dependency_edges=edges,external_dependencies_require_review=sorted(external),source_unchanged=True,root_roster_verified=False,rendered_motion=False,visual_acceptance=False,release_eligible=False,publication_authority=False)
with out.open('x',encoding='utf8') as f:json.dump(doc,f,indent=2)
u.log(f'STUDIO_VENDOR_GRASS_INVENTORY vendor={a["vendor"]} meshes={len(meshes)} materials={len(mats)} native_root_proof=0 optical=0 release=0')
