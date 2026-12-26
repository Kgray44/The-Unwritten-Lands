"""Separate reviewed owner03 launcher. Default is read-only; no automated controls or release."""
from pathlib import Path
import argparse,hashlib,json,os,re,subprocess,sys
R=Path(r'D:\UnwrittenLands'); E=R/'Evidence'; C=R/'WildwoodStudioRuntime/a724ed927c96'; W=C/'Project'
P=R/'StudioHanamiResearchProfiles/Hanami-PrivatePreview03-Owner'
def req(ok,m):
 if not ok:raise RuntimeError(m)
def sha(p,kind='sha256'):
 req(p.is_file() and p.resolve()==p and not p.is_symlink(),'Exact regular file: '+str(p))
 with p.open('rb')as f:return hashlib.file_digest(f,kind).hexdigest()
def pin(p,h):
 req(re.fullmatch('[a-f0-9]{64}',h) and sha(p)==h,'Exact proof: '+str(p));return p
def j(p):return json.loads(p.read_bytes())
def canon(x):return json.dumps(x,sort_keys=True,indent=2).encode()
def evidence(row):
 p=Path(row['path']);req(p.resolve()==p and p.is_relative_to(E),'Exact private evidence location')
 return pin(p,row['sha256'])
def immutable(dst,data):
 req(dst.is_relative_to(P),'Isolated profile only')
 if dst.exists():req(dst.is_file() and dst.read_bytes()==data,'Existing owner approval differs')
 else:
  with dst.open('xb')as f:f.write(data)
def retained():
 old=(R/'latest.json',R/'lantern-preview.json',R/'PlayHanamiResearchPreview.cmd',R/'WildwoodStudioRuntime/4c4c6c07dada/studio-copy.json',R/'WildwoodStudioRuntime/4c4c6c07dada/Project/Binaries/Win64/UnrealEditor-UnwrittenLands.dll',C/'studio-copy.json',W/'Binaries/Win64/UnrealEditor-UnwrittenLands.dll')
 d={str(p):sha(p)for p in old}
 for root in (R/'StudioPlayerProfile',R/'StudioPlayerProfileV2',R/'StudioHanamiResearchProfiles/Hanami-PrivatePreview02-Owner'):
  for p in(root/'Saved/SaveGames').rglob('*'):
   if p.is_file():d[str(p)]=sha(p)
 return d
def inspect(a):
 p=a.approval;req(p.is_relative_to(E) and p.resolve()==p,'Exact private root review')
 o=j(pin(p,a.approval_sha));req(o['status']=='ROOT_REVIEWED_HANAMI_PREVIEW03_OWNER_BUILD' and o['scope']=='PRIVATE_RESEARCH_ONLY' and o['mask']==2447 and o['no_save'] and o['live_climate'] and o['shared_sward'] and o['antirepeat3m'] and not o['bracken_d'] and not o['release_eligible'] and not o['publication_authority'],'Exact reviewed experimental recipe')
 src=o['source'];req(re.fullmatch('[a-f0-9]{40}',src),'Exact final native source')
 c=j(pin(C/'studio-copy.json',o['copy_sha256']));req(c['source']==src and c['project']==str(W) and not c.get('package_built',False),'Exact frozen new owner runtime')
 dll=pin(W/'Binaries/Win64/UnrealEditor-UnwrittenLands.dll',o['dll_sha256'])
 pin(W/'UnwrittenLands.uproject',c['project_sha256']);pin(W/'Config/DefaultEngine.ini',c['private_renderer_sha256'])
 header=pin(W/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview03OwnerPrivate.h',o['private_header_sha256'])
 decision=evidence(o['research_decision']);d=j(decision)
 dh=sha(decision,'sha1')
 req(('TEXT("'+dh+'")').encode() in header.read_bytes(),'Exact compiled review decision seal')
 req(d['status']=='ROOT_REVIEWED_HANAMI_PREVIEW03_FEEDBACK_RESEARCH' and d['mask']==2447 and d['feedback_access_reviewed'] and d['actual_physical_qualification'] and d['grass_roots_verified'] and d['material_verified'] and not d['bracken_d'] and not d['release_eligible'],'Exact root-reviewed physically qualified feedback access, not product acceptance')
 req(d['final_visual_accepted'] is False and d['final_frame_pacing_accepted'] is False and d['known_limitations']==['DISCONTINUOUS_GRASS_PATCHES','UNRESOLVED_FAR_BARE_SLOPES','VISIBLE_FRAME_PACING_TAILS','NO_BRACKEN_D','NO_FINAL_WATER_OR_LIGHTING_ACCEPTANCE'],'Explicit actual unresolved feedback limits')
 req(d['prior_native']['sha256']=='517fb0cd5f731719ffcc87dee06f28375ad7d7f2c10aa1e6b868e32e846f5a2d','Exact actual physically qualified8749 source')
 actual=j(evidence(d['prior_native']));req(actual['source']=='8749f15feba727ce15e8c802de49bddd5e545b80' and actual['status']=='ACTUAL_PREVIEW02_RICH_MAP_COMPOSITE_GEO_FOREST_FIELD_GPU_PENDING_INDEPENDENT_REVIEW' and actual['actual_game_exit']==0 and actual['retention_before']==actual['retention_after'] and not actual['release_eligible'],'Exact real full physical/raster native proof')
 rq=actual['actual']['rich_map_composite'];req(len(rq['shared_sward']['actual_rows'])==174 and all(int(x['near_roots_6m'])>0 for x in rq['shared_sward']['stations'] if x['field']=='1' and x['station'] in ('1','2','3')) and rq['antirepeat3m']['actual_material']['actual_scalar']=='1' and 'bracken_d' not in rq,'Actual grass source readback, actual3m and D inactive')
 metrics=[x for name in ('forest','field') for x in actual['actual']['phases'][name]['walk']['actual_movement_performance']]
 evidence_metrics=dict(wall_fps_min=min(float(x['wall_fps'])for x in metrics),wall_fps_max=max(float(x['wall_fps'])for x in metrics),one_percent_low_min=min(float(x['one_percent_low_fps'])for x in metrics),p95_ms_max=max(float(x['p95_ms'])for x in metrics),p99_ms_max=max(float(x['p99_ms'])for x in metrics))
 req(d['actual_fixture_performance']==evidence_metrics,'No suppressed frame-pacing tails')
 req(d['independent_visual_hold']['sha256']=='ed8bfe1d7d462e8f25561204f70c70ceb21d2bb2fdc692f90f4eeb7f264aab24','Exact independent far-surface visual HOLD')
 review=j(evidence(d['independent_visual_hold']));req(review['status']=='ACTUAL_COMPOSITE_SCREENING_NOT_CAUSAL_PAIR' and review['visual_acceptance'] is False and review['release'] is False,'Do not reinterpret visual hold as acceptance')
 for row in d['actual_research_proofs']:evidence(row)
 req(len(d['actual_research_proofs'])>=2,'Actual native and independent review')
 inventory={p.relative_to(W).as_posix():p.stat().st_size for p in(W/'Content').rglob('*')if p.is_file()}
 req(len(inventory)==o['content_count']==1646 and hashlib.sha256(canon(inventory)).hexdigest()==o['content_map']=='5213019d6c03101ea09e8dfaba3d384393f4b1775e2b50d87a66726de1de6628','Exact actual admitted content inventory')
 for phase,status in (('compile','ACTUAL_EDITOR_COMPILE_ONLY_PASS'),('route','LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW'),('geography','LOCAL_EDITOR_COVERAGE_PASS_PENDING_VISUAL_REVIEW')):
  row=o['normal_receipts'][phase];v=j(evidence(row));req(v['source']==src and v['status']==status and v['editor_exit']==0 and v['editor_dll_sha256']==o['dll_sha256'] and v['copy_receipt_sha256']==o['copy_sha256'] and (phase=='compile' or v['game_exit']==0),'Exact final ordinary native '+phase)
  evidence(dict(path=row['raw_path'],sha256=row['raw_sha256']))
 required={
  'StudioYoshinoReceipt.json':'c0b8e2840dfc1ca6ef68d7a309872c3f7d3c35a69c2d8b23ba4583e402e12318',
  'StudioHanamiPetalReceipt.json':'c3d9f9c8409a166a1df55a5262075ebd7eceac499c513abe8a00318a6ce47588',
  'StudioSharedSwardAdmission.json':'8f53158bf4d2cea8c348628329843a64a88f22a5359fa4da67ee0470c89a103c'}
 rows=o['private_profile_receipts'];req(len(rows)==len(required) and {row['name']:row['sha256']for row in rows}==required,'Exact private receipt roster, no D')
 for row in rows:evidence(row)
 pin(W/'Content/Foundry/StudioTerrain/HanamiGroundAntiRepeat3m/M_HanamiGroundAntiRepeat3m.uasset','41596c4e9f480bef69109fa4e215994f3c6ceb19b193468bb3dfff6754c01ee6')
 if a.launch:
  smoke=j(evidence(o['attended_smoke']));req(smoke['source']==src and smoke['dll_sha256']==o['dll_sha256'] and smoke['copy_sha256']==o['copy_sha256'] and smoke['actual_user_control'] and smoke['actual_return_reentry'] and smoke['actual_no_ordinary_save_mutation'] and smoke['actual_game_exit']==0 and smoke['feedback_playable_reviewed'] and smoke['final_visual_accepted'] is False and smoke['final_frame_pacing_accepted'] is False,'Actual same-build two-visit attended smoke, scoped feedback access')
 manifest='\n'.join(('HANAMI_PRIVATE_PREVIEW03_REVIEWED_OWNER',src,sha(dll,'sha1'),o['copy_sha256'],o['content_map'],'2447',dh,o['research_decision']['sha256'],sha(C/'studio-copy.json','sha1'))).encode()
 req(manifest.count(b'\n')==8 and not manifest.endswith(b'\n'),'Exact native rows')
 return o,decision,manifest
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--approval',type=Path,required=True);p.add_argument('--approval-sha',required=True)
 g=p.add_mutually_exclusive_group(required=True);g.add_argument('--inspect',action='store_true');g.add_argument('--owner-smoke',action='store_true');g.add_argument('--launch',action='store_true')
 p.add_argument('--smoke-attempt');a=p.parse_args();req((a.owner_smoke and a.smoke_attempt and re.fullmatch('[a-z0-9-]{1,24}',a.smoke_attempt))or(not a.owner_smoke and not a.smoke_attempt),'Fresh explicit smoke label')
 o,decision,manifest=inspect(a)
 if a.inspect:print(json.dumps(dict(status='EXACT_REVIEWED_PREVIEW03_OWNER_READ_ONLY_READY',source=o['source'],profile=str(P),native=False,release=False)));return
 # Root-owned real smoke or user-invoked launcher only, same existing shared slot.
 sys.dont_write_bytecode=True;sys.path.insert(0,str(Path(__file__).resolve().parents[1]));os.environ['UNWRITTEN_D_BUILD']='1'
 import DStorageProfile as Storage,Package as Worker,StudioNative as Native,OwnerLaunchQueue as Queue
 req(Worker.D_ONLY and Worker.ROOT==R,'D-only shared worker')
 def idle():req(not Worker.playing() and not Native.foreign_native() and not Worker.ACTIVE.exists() and not Worker.PENDING.exists() and not(R/'gaming-mode.gate').exists(),'Owner/native/gaming active')
 def blocker():
  if Worker.ACTIVE.exists() or Worker.PENDING.exists():return 'a protected packaging request is still active'
  if (R/'gaming-mode.gate').exists() or Worker.playing():return 'another owner play session or its exit grace is active'
  if Native.foreign_native():return 'another native process is active'
  return None
 # Only an actual user launch queues priority; root diagnostic smoke keeps
 # its original nonblocking admission and cannot impersonate the owner.
 slot=Queue.wait_for_worker(Worker._byte_lock,lambda:Worker.lock('worker',owner_priority=True),blocker,emit=lambda s:print(s,flush=True)) if a.launch else Worker.lock('worker')
 with slot:
  idle();Worker.preflight();req(inspect(a)==(o,decision,manifest),'Exact under-lock approval');before=retained()
  P.mkdir(parents=True,exist_ok=True);req(P.resolve()==P and not P.is_symlink(),'Exact isolated owner profile')
  for row in o['private_profile_receipts']:immutable(P/row['name'],evidence(row).read_bytes())
  immutable(P/'HanamiPreview03-reviewed-research.json',decision.read_bytes())
  immutable(P/'HanamiPreview03.manifest',manifest)
  flags=['-game','-StudioHanamiPreview03','-WildwoodStudioProject','-SaveToUserDir','-StudioCC0Production','-WildwoodStudioGroundTrial','-StudioSeatWitness','-StudioBiomePopulationTrial',f'-UserDir={P}',f'-StudioHanamiPreview03ManifestSHA1={sha(P/"HanamiPreview03.manifest","sha1")}','-Windowed','-NoSplash']
  if a.owner_smoke:
   logs=P/'Saved/Logs';logs.mkdir(parents=True,exist_ok=True);log=logs/('HanamiPreview03Smoke-'+a.smoke_attempt+'.log')
   receipt=E/f'hanami-preview03-{o["source"][:8]}-{a.smoke_attempt}-actual-runtime.json';req(not log.exists() and not receipt.exists(),'Fresh smoke log/receipt')
   flags.extend(('-StudioHanamiPreview03Smoke',f'-ABSLOG={log}'))
  editor=Path.home()/'Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe';req(editor.is_file(),'Installed UE5.9 editor')
  env={**os.environ,**Storage.environment()}
  idle()
  # Start normal Windward menu, not a scripted teleport, route, test or quit.
  proc=subprocess.Popen([str(editor),str(W/'UnwrittenLands.uproject'),'/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode',*flags],cwd=W,env=env)
  print(json.dumps(dict(status='ATTENDED_PREVIEW03_RUNNING',pid=proc.pid,profile=str(P),smoke=a.owner_smoke)),flush=True)
  ec=proc.wait();after=retained()
  if a.owner_smoke:
   out=dict(status='ACTUAL_ATTENDED_PREVIEW03_RUNTIME_TERMINAL_PENDING_CONTROL_REVIEW',source=o['source'],dll_sha256=o['dll_sha256'],copy_sha256=o['copy_sha256'],profile=str(P),actual_game_exit=ec,actual_log=str(log),actual_log_sha256=sha(log),retention_before=before,retention_after=after,ordinary_save_mutation=before!=after,release_eligible=False)
   with receipt.open('xb')as f:f.write(canon(out));print(str(receipt),sha(receipt))
  req(ec==0 and before==after,'Clean attended terminal, previous owner/ordinary preserved')
if __name__=='__main__':main()
