"""Fresh separate native process after first-time grass author; promote only exact verified candidate."""
from pathlib import Path
import hashlib,json,os,sys,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\Wildwood-Lantern-Hollow')
assert os.environ.get('UNWRITTEN_LANTERN_ECOLOGY_AUTHOR')=='1'
assert not(root.parent/'lantern-private-installed.json').exists()
sys.path.insert(0,str(root/'Tools/Verdant/Lantern'))
from GrassOpacity import SOURCE,DERIVED
from GrassDurable import assert_pair
stage=root/'Saved/LanternPrivate';rp=stage/'receipt.json';sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
pending=stage/'grass-new-pending.json';proof=json.loads(pending.read_text());prior=sha(rp)
assert prior==proof['prior_receipt_sha256']==os.environ['UNWRITTEN_LANTERN_PRIOR_RECEIPT']
assert proof['native_pre_save_blend_override'] is True and proof['native_post_save_blend_override'] is True
old=json.loads(rp.read_text());candidate=proof['candidate_receipt']
pr={q['package']:q for q in old['files']};cur={q['package']:q for q in candidate['files']}
rel='Content/'+DERIVED.removeprefix('/Game/')+'.uasset'
assert set(cur)-set(pr)=={rel} and all(cur[k]==v for k,v in pr.items())
for p,row in cur.items():
    f=root/p;assert f.stat().st_size==row['bytes'] and sha(f)==row['sha256'],p
source=u.load_asset(SOURCE);target=u.load_asset(DERIVED)
assert list(assert_pair(source,target,u,u.MaterialEditingLibrary,True))==proof['base_snapshot_post_save']
assert sha(root/rel)==cur[rel]['sha256'] and sha(rp)==prior
candidate['runtime_grass_opaque'].update(serialized_reopen_verified=True,native_pre_save_blend_override=True,
    native_post_save_blend_override=True,native_fresh_process_blend_override=True)
tmp=rp.with_suffix('.pending');assert not tmp.exists();tmp.write_text(json.dumps(candidate,indent=2));tmp.replace(rp)
u.log('LANTERN_GRASS_DURABLE_REOPEN fresh=1 source_unchanged=1 opaque=1 all_effective_surface_preserved=1 receipt='+sha(rp)+' runtime='+cur[rel]['sha256'])
