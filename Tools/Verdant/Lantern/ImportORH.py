"""Run on private staged project with UE-Python; never original Reach.
Import derived exact scanned AO/roughness/height into existing private package.
"""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name!='Reach'
import hashlib, json
stage=root/'Saved/LanternPrivate'; receipt=json.loads((stage/'receipt.json').read_text())
for folder,name in [('/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Textures','T_WildwoodLantern_ORH'),('/Game/Foundry/Scans/Cliff/xibjbg3_tier_1/Textures','T_WildwoodLantern_CliffORH')]:
    path=folder+'/'+name; file=stage/(name+'.png'); assert file.is_file(),file
    if not u.EditorAssetLibrary.does_asset_exist(path):
        task=u.AssetImportTask(); task.set_editor_property('filename',str(file)); task.set_editor_property('destination_path',folder)
        task.set_editor_property('destination_name',name); task.set_editor_property('automated',True)
        task.set_editor_property('replace_existing',False); task.set_editor_property('save',False)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture=u.load_asset(path); assert isinstance(texture,u.Texture2D),path
    texture.set_editor_property('srgb',False); texture.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    assert u.EditorAssetLibrary.save_loaded_asset(texture,False)
    u.log('LANTERN_PACKED_ORH '+texture.get_path_name())
    package=root/'Content'/(path[6:]+'.uasset'); assert package.is_file()
    with package.open('rb') as f: checksum=hashlib.file_digest(f,'sha256').hexdigest()
    row={'package':package.relative_to(root).as_posix(),'bytes':package.stat().st_size,'sha256':checksum,'derived':True}
    receipt['files']=[r for r in receipt['files'] if r['package']!=row['package']]+[row]
receipt['bytes']=sum(row['bytes'] for row in receipt['files']); (stage/'receipt.json').write_text(json.dumps(receipt,indent=2))
