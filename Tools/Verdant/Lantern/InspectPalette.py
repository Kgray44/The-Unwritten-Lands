"""Read-only exact asset preflight after private ORH import. Does not open game or alter reference."""
from pathlib import Path
import json, unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name!='Reach'
manifest=json.loads((root/'Tools/Verdant/Lantern/Palette.json').read_text())
receipt=json.loads((root/'Saved/LanternPrivate/receipt.json').read_text())
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(receipt['cook_roots']+['/InterchangeAssets'],True)
opts=u.AssetRegistryDependencyOptions(include_hard_package_references=True, include_soft_package_references=False, include_searchable_names=False, include_soft_management_references=False, include_hard_management_references=False)
rows=[];missing=[]
for role, entries in manifest['palette'].items():
    for entry in entries:
        p=entry['package']; asset=u.load_asset(p)
        expected=u.SkeletalMesh if role in ('Spruce','SpruceSapling') else u.StaticMesh
        assert isinstance(asset,expected),(p,type(asset),expected)
        bounds=asset.get_bounds(); box=bounds.box_extent; origin=bounds.origin
        assert min(box.x,box.y,box.z)>.001,(p,str(bounds))
        data={'role':role,'package':asset.get_path_name(),'class':asset.get_class().get_name(),'bounds_cm':[2*box.x,2*box.y,2*box.z], 'origin_cm':[origin.x,origin.y,origin.z]}
        try: data['nanite']=str(asset.get_editor_property('nanite_settings'))
        except Exception: data['nanite']='unavailable'
        try: data['user_data']=[x.get_class().get_name() for x in asset.get_editor_property('asset_user_data') if x]
        except Exception: data['user_data']=[]
        if isinstance(asset,u.StaticMesh):
            materials=[asset.get_material(i) for i in range(asset.get_num_sections(0))]
            assert all(materials),p; data['materials']=[m.get_path_name() for m in materials]
        else:
            data['materials']=[m.material_interface.get_path_name() for m in asset.get_editor_property('materials') if m.material_interface]
        rows.append(data)
# Resolve all hard package dependencies recursively by existence in this private project.
roots=[e['package'] for entries in manifest['palette'].values() for e in entries]+[manifest['floor'],receipt['cook_map']]
# New comparison-only graph is part of the same private hard-dependency proof.
ground=receipt.get('runtime_ground_derivation')
if ground:
    roots.extend((ground['runtime_master'],ground['runtime_instance']))
    assert isinstance(u.load_asset(ground['runtime_instance']),u.MaterialInstanceConstant)
seen=set();queue=list(roots)
while queue:
    p=queue.pop()
    if p in seen:continue
    seen.add(p)
    for name in registry.get_dependencies(u.Name(p),opts) or []:
        dependency=str(name)
        if dependency.startswith('/Script/'):continue
        # EditorAssetLibrary's package lookup excludes some mounted plugin
        # content. A real object load, not mere disk presence, is the fallback.
        if not u.EditorAssetLibrary.does_asset_exist(dependency) and not u.load_asset(dependency):
            missing.append({'owner':p,'dependency':dependency})
        if dependency.startswith('/Game/'):queue.append(dependency)
collection=u.load_asset('/Game/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor')
assert isinstance(collection,u.MaterialParameterCollection),'Black Alder wind collection unavailable'
wind={'scalar_names':[str(n) for n in collection.get_scalar_parameter_names()],'vector_names':[str(n) for n in collection.get_vector_parameter_names()]}
result={'source_revision':manifest['source_revision'],'assets':rows,'hard_dependencies_checked':len(seen),'missing':missing,'source_wind_collection':wind}
(root/'Saved/LanternPrivate/native-assets.json').write_text(json.dumps(result,indent=2))
u.log(f'LANTERN_PRIVATE_ASSETS assets={len(rows)} dependencies={len(seen)} missing={len(missing)}')
assert not missing,missing[:15]
