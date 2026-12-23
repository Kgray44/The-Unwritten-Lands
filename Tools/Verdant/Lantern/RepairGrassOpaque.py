"""Exclusive artist pass 1: repair exact previously admitted private material, no receipt promotion."""
from pathlib import Path
import hashlib,json,os,shutil,sys,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\Wildwood-Lantern-Hollow')
assert os.environ.get('UNWRITTEN_LANTERN_ECOLOGY_AUTHOR')=='1'
assert not(root.parent/'lantern-private-installed.json').exists()
sys.path.insert(0,str(root/'Tools/Verdant/Lantern'))
from GrassOpacity import SOURCE,DERIVED
from GrassDurable import assert_pair,base_snapshot,unrelated
lib=u.MaterialEditingLibrary;assets=u.EditorAssetLibrary
stage=root/'Saved/LanternPrivate';rp=stage/'receipt.json';sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
prior=sha(rp);assert prior==os.environ['UNWRITTEN_LANTERN_PRIOR_RECEIPT']=='01f2197dead3dc91f06454690a75e1e5e051ec1b6bb8c69f12b551227c844294'
r=json.loads(rp.read_text());rows={q['package']:q for q in r['files']}
file=lambda pack:root/'Content'/(pack.removeprefix('/Game/')+'.uasset')
src,dst=file(SOURCE),file(DERIVED);old=sha(dst)
assert old=='d15ed1b5b5e9c977d6264c83fff5371109bcfdee439081f5b4bddd0e448ced97'
assert old==rows[dst.relative_to(root).as_posix()]['sha256']==r['runtime_grass_opaque']['runtime_sha256']
assert sha(src)==rows[src.relative_to(root).as_posix()]['sha256']==r['runtime_grass_opaque']['source_sha256']
source=u.load_asset(SOURCE);target=u.load_asset(DERIVED)
before=assert_pair(source,target,u,lib,False)
backup=stage/('GrassDurableRollback-'+prior[:16]);backup.mkdir(exist_ok=False)
shutil.copy2(rp,backup/'receipt.json');shutil.copy2(dst,backup/dst.name)
assert sha(backup/'receipt.json')==prior and sha(backup/dst.name)==old
# Only mutate the actual destination wrapper once. A second "comparison"
# wrapper is live in UE Python and MUST NOT be changed.
props=target.get_editor_property('base_property_overrides')
props.set_editor_property('override_blend_mode',True);props.set_editor_property('blend_mode',u.BlendMode.BLEND_OPAQUE)
target.set_editor_property('base_property_overrides',props);lib.update_material_instance(target)
pre=assert_pair(source,target,u,lib,True)
assert pre[0]==before[0] and unrelated(pre[1])==unrelated(before[1])
assert assets.save_loaded_asset(target,False)
post=assert_pair(source,target,u,lib,True)
assert post==pre and sha(src)==r['runtime_grass_opaque']['source_sha256']
new=sha(dst);assert new!=old and sha(rp)==prior
pending=stage/'grass-durable-pending.json';assert not pending.exists()
pending.write_text(json.dumps({'prior_receipt_sha256':prior,'old_package_sha256':old,'new_package_sha256':new,'new_package_bytes':dst.stat().st_size,
    'source_sha256':sha(src),'base_snapshot_before':before,'base_snapshot_pre_save':pre,'base_snapshot_post_save':post,
    'same_parent':True,'all_effective_surface_preserved':True,'native_pre_save_blend_override':True,'native_post_save_blend_override':True},indent=2))
u.log('LANTERN_GRASS_DURABLE_AUTHOR pre_save=1 post_save=1 pending_only=1 old='+old+' new='+new)
