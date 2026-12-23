"""Private native copy of actual spruce shader graph, excluding editor plugin.

Duplicate the exact source master and its required real material/texture
assets using UE's native asset API; remap only plugin object references in
cloned graph nodes. Keep material-instance overrides and original licensed
source files intact. No proprietary fallback shader or engine edits.
"""
from pathlib import Path
import hashlib,json,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name=='Wildwood-Lantern-Hollow'
stage=root/'Saved/LanternPrivate';rp=stage/'receipt.json';receipt=json.loads(rp.read_text());rows={x['package']:x for x in receipt['files']}
prefix='/ProceduralVegetationEditor/'
master=prefix+'SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees'
dest_root='/Game/Megaplant_Library/RuntimeMaterials/'
plugin=Path(u.Paths.convert_relative_path_to_full(u.Paths.engine_plugins_dir()))/'Experimental/ProceduralVegetationEditor/Content'
registry=u.AssetRegistryHelpers.get_asset_registry();registry.scan_paths_synchronous([prefix.rstrip('/')],True)
opts=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True,include_searchable_names=False,include_hard_management_references=False,include_soft_management_references=False)

def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def deps(p):return [str(x) for x in registry.get_dependencies(u.Name(p),opts) or []]
def source_file(p):return plugin/(p.removeprefix(prefix)+'.uasset')
def dest_file(p):return root/'Content'/(p.removeprefix('/Game/')+'.uasset')
def asset_path(o):return o.get_path_name().split('.',1)[0]
def runtime_path(p):return dest_root+p.removeprefix(prefix)
# Transitive graph only. Never copy unrelated plugin sample/authoring assets.
needed=set();pending=[master]
while pending:
    p=pending.pop()
    if p in needed:continue
    assert p.startswith(prefix) and source_file(p).is_file(),p
    needed.add(p);pending.extend(d for d in deps(p) if d.startswith(prefix))
(stage/'source-material-closure.json').write_text(json.dumps({p:deps(p) for p in sorted(needed)},indent=2))
objects={};audit=[]
for p in sorted(needed):
    old=u.load_asset(p);assert old,p
    allowed=isinstance(old,(u.Material,u.MaterialFunction,u.Texture,u.MaterialParameterCollection))
    assert allowed,(p,old.get_class().get_name(),'Editor-only/non-material dependency not admitted')
    dst=runtime_path(p)
    new=u.load_asset(dst) if u.EditorAssetLibrary.does_asset_exist(dst) else u.EditorAssetLibrary.duplicate_asset(p,dst)
    assert new and new.get_class()==old.get_class(),(p,dst)
    objects[p]=(old,new)
lib=u.MaterialEditingLibrary

def expressions(o):
    if isinstance(o,u.Material):return list(lib.get_material_expressions(o))
    if isinstance(o,u.MaterialFunction):return list(lib.get_material_function_expressions(o))
    return []

def signature(o):return [x.get_class().get_name() for x in expressions(o) if x]

for p,(old,new) in objects.items():
    before=signature(old);assert signature(new)==before,(p,'cloned graph node classes changed')
    changed=[]
    for node in expressions(new):
        if not node:continue
        for prop in ('material_function','texture','collection','virtual_texture','runtime_virtual_texture','font','curve','material'):
            try: value=node.get_editor_property(prop)
            except Exception:continue
            if not isinstance(value,u.Object) or not asset_path(value).startswith(prefix):continue
            source=asset_path(value);assert source in objects,(p,node,prop,source)
            replacement=objects[source][1]
            if prop=='material_function':assert node.set_material_function(replacement),(p,node,source)
            else:node.set_editor_property(prop,replacement)
            assert asset_path(node.get_editor_property(prop))==runtime_path(source),(p,prop)
            changed.append({'node':node.get_name(),'property':prop,'source':source,'runtime':runtime_path(source)})
    assert signature(new)==before,(p,'remapping changed graph node classes')
    # Exact duplicate retains all graph node types, GUID-connected topology,
    # parameter definitions and material settings; edits only object paths.
    assert u.EditorAssetLibrary.save_loaded_asset(new,False),p
    file=dest_file(runtime_path(p));original=source_file(p);assert file.is_file(),file
    rel=file.relative_to(root).as_posix();rows[rel]={'package':rel,'bytes':file.stat().st_size,'sha256':sha(file),'source_sha256':sha(original),'source_bytes':original.stat().st_size,'source_package':p,'derived':True,'derivation':'Duplicate actual UE source material dependency; remap editor-only asset paths only'}
    audit.append({'source':p,'runtime':runtime_path(p),'class':new.get_class().get_name(),'nodes':len(before),'remapped':changed,'source_sha256':rows[rel]['source_sha256'],'runtime_sha256':rows[rel]['sha256']})

# UE material masters serialize flattened CachedExpressionData. Individual
# graph expressions are already remapped above, but refresh the native
# function graph resources and material before the final package save so the
# original editor-plugin references are not carried by that cache.
for p,(old,new) in objects.items():
    if isinstance(new,u.MaterialFunction):
        lib.update_material_function(new)
        assert u.EditorAssetLibrary.save_loaded_asset(new,False),p
for p,(old,new) in objects.items():
    if isinstance(new,u.Material):
        try:
            errors=lib.recompile_material(new)
        except RuntimeError as exc:
            # Installed UE 5.9 RecompileMaterialInternal applies graph edits
            # BEFORE reporting RequireRenderer. A NullRHI commandlet can
            # refresh serialized graph caches but cannot attest shader output;
            # leave actual shader qualification to the real private cook.
            if 'this editor has no renderer' not in str(exc):raise
            u.log('LANTERN_MATERIAL_CACHE refreshed without renderer; real cook still required')
            errors=[]
        assert not errors,(p,errors)
        assert u.EditorAssetLibrary.save_loaded_asset(new,False),p
for record in audit:
    f=dest_file(record['runtime']); rel=f.relative_to(root).as_posix()
    rows[rel]['bytes']=f.stat().st_size;rows[rel]['sha256']=sha(f);record['runtime_sha256']=rows[rel]['sha256']

# The same two actual spruce instances retain every explicit parameter override.
instance_root='/Game/Megaplant_Library/Tree_Norway_Spruce/Materials/'
for name in ('MI_Norway_Spruce_Bark_01','MI_Norway_Spruce_Foliage_01'):
    p=instance_root+name;asset=u.load_asset(p);assert isinstance(asset,u.MaterialInstanceConstant),p
    original_parent=asset.get_editor_property('parent');assert asset_path(original_parent) in (master,runtime_path(master)),p
    props=('scalar_parameter_values','vector_parameter_values','texture_parameter_values','static_parameters')
    def values():
        result={}
        for prop in props:
            try:result[prop]=str(asset.get_editor_property(prop))
            except Exception:pass
        return result
    before=values();assert {'scalar_parameter_values','vector_parameter_values','texture_parameter_values'}<=set(before),p
    lib.set_material_instance_parent(asset,objects[master][1]);assert asset_path(asset.get_editor_property('parent'))==runtime_path(master),p
    assert values()==before,(p,'instance parameter overrides changed')
    assert u.EditorAssetLibrary.save_loaded_asset(asset,False),p
    file=dest_file(p);rel=file.relative_to(root).as_posix();old=rows[rel]
    rows[rel]={**old,'source_sha256':old.get('source_sha256',old['sha256']),'source_bytes':old.get('source_bytes',old['bytes']),'bytes':file.stat().st_size,'sha256':sha(file),'derived':True,'derivation':'Reparent same source spruce instance to exact private duplicate of source master; explicit overrides unchanged'}
    audit.append({'source':p,'runtime':p,'parent':runtime_path(master),'explicit_override_properties':list(before),'source_sha256':rows[rel]['source_sha256'],'runtime_sha256':rows[rel]['sha256']})
# Refresh saved asset registry before admitting any package; no plugin ref may remain.
registry.scan_files_synchronous([str(dest_file(x['runtime'])) for x in audit],True)
remaining=[{'source':x['runtime'],'dependency':d} for x in audit for d in deps(x['runtime']) if d.startswith(prefix)]
(stage/'runtime-materials.json').write_text(json.dumps({'assets':audit,'remaining':remaining},indent=2))
assert not remaining,('Unresolved source shader dependency',remaining)
receipt['files']=list(rows.values());receipt['bytes']=sum(x['bytes'] for x in rows.values());receipt['runtime_material_derivation']={'source_master':master,'runtime_master':runtime_path(master),'copied_assets':len(needed),'reparented_instances':2,'remaining_editor_dependencies':remaining}
tmp=rp.with_suffix('.pending');tmp.write_text(json.dumps(receipt,indent=2));tmp.replace(rp)
u.log(f'LANTERN_RUNTIME_MATERIALS copies={len(needed)} instances=2 editor_refs=0')
