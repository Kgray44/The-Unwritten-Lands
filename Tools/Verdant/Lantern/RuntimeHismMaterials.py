"""Bake actual source material instance usage for HISM private staging.

No material graphs, textures, opacity, parameters or public assets changed.
Original private Foundry level used individual static actors, not HISM;
therefore source Nanite usage does not imply instancing shader permutations.
"""
from pathlib import Path
import hashlib,json,sys,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name=='Wildwood-Lantern-Hollow'
sys.path.insert(0,str(root/'Tools'))
from LanternPrivate import TWIG_REQUIRED,TWIG_BARK
stage=root/'Saved/LanternPrivate';rp=stage/'receipt.json';receipt=json.loads(rp.read_text())
files={r['package']:r for r in receipt['files']}
manifest=json.loads((root/'Tools/Verdant/Lantern/Palette.json').read_text())
lib=u.MaterialEditingLibrary;usage=u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES;nanite=u.MaterialUsage.MATUSAGE_NANITE
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()

def props(m):
    result={}
    for k in ('parent','scalar_parameter_values','vector_parameter_values','texture_parameter_values','static_parameters','base_property_overrides'):
        try:result[k]=str(m.get_editor_property(k))
        except Exception:pass
    return result

# Enumerate real mesh material slots from live UStaticMesh, not a manually
# guessed set or only the seven warnings observed on the first native route.
assets={}; twig=[]
for role,entries in manifest['palette'].items():
    if role in ('Spruce','SpruceSapling'):continue
    for entry in entries:
        mesh=u.load_asset(entry['package']); assert isinstance(mesh,u.StaticMesh),entry
        materials=[slot.material_interface for slot in mesh.get_editor_property('static_materials')]
        assert materials and all(materials),entry
        for m in materials:
            name=m.get_path_name().split('.')[0];assert name.startswith(('/Game/Foundry/Scans/','/Game/BlackAlder/')) or (role=='Twig' and name=='/Game/'+TWIG_BARK.removeprefix('Content/').removesuffix('.uasset')),name
            assets[name]=m
        if role=='Twig':
            package=entry['package'];file='Content/'+package.removeprefix('/Game/')+'.uasset'
            assert file in TWIG_REQUIRED and len(materials)==1
            h,size,expected=TWIG_REQUIRED[file]
            path=root/file; box=mesh.get_bounds().box_extent; bounds=[2*box.x,2*box.y,2*box.z]
            assert path.stat().st_size==size and sha(path)==h and all(abs(x-y)<.01 for x,y in zip(bounds,expected))
            assert files[file]['sha256']==h and files[file]['bytes']==size
            twig.append({'file':file,'sha256':h,'bounds_cm':bounds,'material':materials[0].get_path_name().split('.')[0]})
assert len(assets)>=17 and {x['file'] for x in twig}==set(TWIG_REQUIRED),assets.keys()
rows=[]
for package,material in sorted(assets.items()):
    assert isinstance(material,u.MaterialInstanceConstant),(package,material.get_class().get_name())
    path=root/'Content'/Path(package.removeprefix('/Game/')+'.uasset');rel=path.relative_to(root).as_posix();old=files[rel]
    before=props(material);assert {'parent','scalar_parameter_values','vector_parameter_values','texture_parameter_values'}<=set(before),package
    native_before=lib.has_material_usage(material,nanite);enabled=lib.has_material_usage(material,usage)
    if not enabled:
        lib.set_material_usage_override(material,usage,True,True)
        lib.update_material_instance(material)
        assert lib.has_material_usage_override(material,usage) and lib.has_material_usage(material,usage),package
        assert props(material)==before and lib.has_material_usage(material,nanite)==native_before,package
        assert u.EditorAssetLibrary.save_loaded_asset(material,False),package
    assert lib.has_material_usage(material,usage) and props(material)==before,package
    actual=sha(path)
    if not enabled or actual!=old['sha256']:
        files[rel]={**old,'source_sha256':old.get('source_sha256',old['sha256']),'source_bytes':old.get('source_bytes',old['bytes']),'bytes':path.stat().st_size,'sha256':actual,'derived':True,'derivation':(old.get('derivation','')+'; ' if old.get('derivation') else '')+'Enable actual source material instance InstancedStaticMeshes usage only; parameter overrides unchanged'}
    rows.append({'package':package,'file':rel,'source_sha256':files[rel].get('source_sha256',files[rel]['sha256']),'runtime_sha256':actual,'had_usage':bool(enabled),'instanced_static_meshes':True,'nanite_preserved':True,'parameter_overrides_preserved':True})
    u.log(f'LANTERN_HISM_MATERIAL package={package} before={int(enabled)} after=1')
# Native exact hard/soft dependency closure of all four new source mesh
# candidates, including the existing private copied bark graph. Validate
# before replacing the receipt; a source editor-only reference fails closed.
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.scan_files_synchronous([str(root/x['file']) for x in twig]+[str(root/TWIG_BARK)],True)
options=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,
    include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
pending=['/Game/'+x['file'].removeprefix('Content/').removesuffix('.uasset') for x in twig]
seen=set();missing=[];editor=[]
while pending:
    name=pending.pop()
    if name in seen:continue
    seen.add(name)
    for dependency in registry.get_dependencies(u.Name(name),options) or []:
        dep=str(dependency)
        if dep.startswith('/Script/'):continue
        if dep.startswith('/ProceduralVegetationEditor/'):editor.append((name,dep));continue
        if not u.EditorAssetLibrary.does_asset_exist(dep) and not u.load_asset(dep):missing.append((name,dep))
        if dep.startswith('/Game/'):pending.append(dep)
assert not missing and not editor,(missing,editor)
receipt['runtime_twig_sources']={'source_meshes_unchanged':True,'assets':twig,'dependency_packages_checked':len(seen),'missing_dependencies':missing,'remaining_editor_dependencies':editor}
receipt['files']=list(files.values());receipt['bytes']=sum(r['bytes'] for r in files.values());receipt['runtime_hism_material_usage']={'audited_assets':len(rows),'required_usage':'InstancedStaticMeshes','materials':rows}
(stage/'runtime-hism-materials.json').write_text(json.dumps(rows,indent=2))
pending=rp.with_suffix('.pending');pending.write_text(json.dumps(receipt,indent=2));pending.replace(rp)
u.log(f'LANTERN_HISM_MATERIALS assets={len(rows)} flags_missing=0')
