"""Derive runtime-safe native Megaplant packages from private staged copies.

The original Reach project is never written. Strip EXACTLY the editor-only
ProceduralVegetationLink user-data object, not DynamicWindSkeletalData, source
skeletal geometry, bones, materials, Nanite assembly or animation data. Keep the
editor authoring graph's original package hash and park it outside Content only
after the hard/soft dependency audit proves no remaining runtime references.
"""
from pathlib import Path
import hashlib,json,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name=='Wildwood-Lantern-Hollow'
stage=root/'Saved/LanternPrivate'; receipt_path=stage/'receipt.json'; receipt=json.loads(receipt_path.read_text())
rows={r['package']:r for r in receipt['files']}
registry=u.AssetRegistryHelpers.get_asset_registry()
base='/Game/Megaplant_Library/Tree_Norway_Spruce'
graph=base+'/Tree_Norway_Spruce_01/PVE_Norway_Spruce_01'
registry.scan_paths_synchronous(receipt['cook_roots']+['/ProceduralVegetationEditor'],True)

def digest(path):
    with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def package_file(pkg):
    p=root/'Content'/(pkg.removeprefix('/Game/')+'.uasset');assert p.resolve().is_relative_to(root/'Content/Megaplant_Library') and not p.is_symlink(),p;return p
def classes(asset,prop):
    return [x.get_class().get_name() for x in asset.get_editor_property(prop) if x]
def signature(asset):
    data={'class':asset.get_class().get_name(),'object':asset.get_path_name()}
    if isinstance(asset,u.SkeletalMesh):
        b=asset.get_bounds();data['bounds']=(b.origin.x,b.origin.y,b.origin.z,b.box_extent.x,b.box_extent.y,b.box_extent.z)
        data['skeleton']=asset.get_editor_property('skeleton').get_path_name()
        data['materials']=[m.material_interface.get_path_name() if m.material_interface else '' for m in asset.get_editor_property('materials')]
        data['nanite']=str(asset.get_editor_property('nanite_settings'))
    return data

audit=[]; changed_files=[]
for entry in registry.get_assets_by_path(base,True):
    if str(entry.asset_class_path.asset_name) not in ('SkeletalMesh','Skeleton'):continue
    p=str(entry.package_name);file=package_file(p); rel=file.relative_to(root).as_posix();assert rel in rows,rel
    asset=u.load_asset(p);assert isinstance(asset,(u.SkeletalMesh,u.Skeleton)),p
    before=signature(asset); removed=[]; preserved={}
    for prop in ('asset_user_data','asset_user_data_editor_only'):
        try: original=list(asset.get_editor_property(prop))
        except Exception:
            if prop=='asset_user_data':raise
            continue
        original_names=[x.get_class().get_name() for x in original if x]
        filtered=[x for x in original if not x or x.get_class().get_name()!='ProceduralVegetationLink']
        if len(filtered)!=len(original):
            removed.extend([prop]* (len(original)-len(filtered)))
            asset.set_editor_property(prop,filtered)
        expected=[n for n in original_names if n!='ProceduralVegetationLink']
        assert classes(asset,prop)==expected,(p,prop,expected,classes(asset,prop))
        preserved[prop]=expected
    assert signature(asset)==before,(p,'geometry/material/skeleton signature changed')
    if removed:
        assert u.EditorAssetLibrary.save_loaded_asset(asset,False),p
        changed_files.append(str(file))
    current=digest(file); old=rows[rel]
    if removed or current!=old['sha256']:
        rows[rel]={**old,'source_sha256':old.get('source_sha256',old['sha256']),'source_bytes':old.get('source_bytes',old['bytes']),'sha256':current,'bytes':file.stat().st_size,'derived':True,'derivation':'Strip editor-only ProceduralVegetationLink only'}
    audit.append({'package':p,'removed':removed,'preserved':preserved,'signature':before,'source_sha256':rows[rel].get('source_sha256',rows[rel]['sha256']),'runtime_sha256':current})
if changed_files:registry.scan_files_synchronous(changed_files,True)
opts=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
refs=[str(x) for x in registry.get_referencers(u.Name(graph),opts) or [] if str(x)!=graph]
editor_links=[]
for rel in rows:
    if not rel.endswith(('.uasset','.umap')):continue
    pkg='/Game/'+str(Path(rel).relative_to('Content').with_suffix('')).replace('\\','/')
    if pkg==graph:continue
    for dep in registry.get_dependencies(u.Name(pkg),opts) or []:
        dependency=str(dep)
        if dependency.startswith('/ProceduralVegetationEditor/') or dependency==graph:
            editor_links.append({'owner':pkg,'dependency':dependency})
(stage/'editor-dependency-audit.json').write_text(json.dumps({'graph_referencers':refs,'editor_plugin_links':editor_links},indent=2))
assert not refs and not editor_links,('Authoring graph or editor plugin still referenced',refs,editor_links)
for row in audit:
    deps=[str(x) for x in registry.get_dependencies(u.Name(row['package']),opts) or []]
    assert graph not in deps,(row['package'],deps)
# Exact authored spruce asset-user-data preserving DynamicWind, and native
# package paths, before excluding only the unreferenced editor graph.
for suffix in 'ABCD':
    path=base+'/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_'+suffix
    record=next(r for r in audit if r['package']==path)
    assert any('DynamicWindSkeletalData' in names for names in record['preserved'].values()),record
file=package_file(graph);rel=file.relative_to(root).as_posix();old=rows.pop(rel,None)
previous=receipt.get('excluded_editor_packages',[])
if old:
    assert file.is_file() and digest(file)==old['sha256'],file
    previous=[r for r in previous if r['package']!=rel]+[{**old,'reason':'Editor-only ProceduralVegetation authoring graph, zero native package referencers; preserve private backup'}]
receipt['files']=list(rows.values());receipt['bytes']=sum(r['bytes'] for r in rows.values());receipt['excluded_editor_packages']=previous
receipt['runtime_mesh_derivation']={'metadata_removed':'ProceduralVegetationLink','audited_assets':len(audit),'retained_dynamic_wind':4,'authoring_graph_referencers':refs,'editor_plugin_referencers':editor_links}
(stage/'runtime-meshes.json').write_text(json.dumps({'assets':audit,'excluded':previous,'graph_referencers':refs},indent=2))
tmp=receipt_path.with_suffix('.pending');tmp.write_text(json.dumps(receipt,indent=2));tmp.replace(receipt_path)
u.log(f'LANTERN_RUNTIME_MESHES audited={len(audit)} changed={len(changed_files)} graph_refs={len(refs)} dynamic_wind=4')
