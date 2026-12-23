"""Exclusive artist pass 2: fresh native process reload; only then promote receipt."""
from pathlib import Path
import hashlib,json,os,sys,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\Wildwood-Lantern-Hollow')
assert os.environ.get('UNWRITTEN_LANTERN_ECOLOGY_AUTHOR')=='1'
assert not(root.parent/'lantern-private-installed.json').exists()
sys.path.insert(0,str(root/'Tools/Verdant/Lantern'))
from GrassOpacity import SOURCE,DERIVED
from GrassDurable import assert_pair
lib=u.MaterialEditingLibrary
stage=root/'Saved/LanternPrivate';rp=stage/'receipt.json';sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
pending=stage/'grass-durable-pending.json';proof=json.loads(pending.read_text());prior=sha(rp)
assert prior==proof['prior_receipt_sha256']==os.environ['UNWRITTEN_LANTERN_PRIOR_RECEIPT']
r=json.loads(rp.read_text());rows={q['package']:q for q in r['files']}
file=lambda pack:root/'Content'/(pack.removeprefix('/Game/')+'.uasset')
src,dst=file(SOURCE),file(DERIVED);rel=dst.relative_to(root).as_posix();row=rows[rel]
assert row['sha256']==proof['old_package_sha256'] and sha(dst)==proof['new_package_sha256'] and dst.stat().st_size==proof['new_package_bytes']
assert sha(src)==proof['source_sha256']
# Entire prior ledger must still match except the explicitly pending repair.
for p,x in rows.items():
    f=root/p
    if p==rel:continue
    assert f.stat().st_size==x['bytes'] and sha(f)==x['sha256'],p
source=u.load_asset(SOURCE);target=u.load_asset(DERIVED)
fresh=assert_pair(source,target,u,lib,True)
assert list(fresh)==proof['base_snapshot_post_save']
assert sha(dst)==proof['new_package_sha256'] and sha(rp)==prior
# Fresh process has loaded exact opaque raw properties and preserved effective
# PBR; no material save in this pass. Only now publish repaired private receipt.
row['sha256']=proof['new_package_sha256'];row['bytes']=proof['new_package_bytes']
r['bytes']=sum(x['bytes'] for x in rows.values());r['files']=list(rows.values())
r['runtime_grass_opaque'].update(runtime_sha256=row['sha256'],serialized_reopen_verified=True,
    native_pre_save_blend_override=True,native_post_save_blend_override=True,native_fresh_process_blend_override=True,
    prior_failed_package_sha256=proof['old_package_sha256'])
tmp=rp.with_suffix('.pending');assert not tmp.exists();tmp.write_text(json.dumps(r,indent=2));tmp.replace(rp)
u.log('LANTERN_GRASS_DURABLE_REOPEN fresh=1 source_unchanged=1 opaque=1 all_effective_surface_preserved=1 receipt='+sha(rp)+' runtime='+row['sha256'])
