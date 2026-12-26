"""Strict private frame-source diagnostics, not a release or exact GPU timeline."""
import math,re,statistics
def req(ok,message):
 if not ok:raise ValueError(message)
def fields(raw,key):
 return [dict(re.findall(r'([a-z_0-9]+)=([^ ]+)',x))for x in re.findall(re.escape(key)+r' (.*)',raw)]
def inspect(raw):
 begin=fields(raw,'STUDIO_HANAMI_FRAME_ATTRIBUTION_BEGIN');end=fields(raw,'STUDIO_HANAMI_FRAME_ATTRIBUTION_END')
 frame=fields(raw,'STUDIO_HANAMI_FRAME_ATTRIBUTION');perf=fields(raw,'STUDIO_HANAMI_PERF')
 req(len(begin)==len(end)==1 and begin[0]['overflow']==end[0]['overflow']=='0' and begin[0]['deferred']=='1' and begin[0]['no_exact_gpu_frame_association']=='1','Actual complete bounded deferred witness')
 req(len(frame)==int(begin[0]['rows'])==int(end[0]['rows'])==sum(int(x['frames'])for x in perf) and len(frame)<=8192,'Actual frame population equals existing measured route')
 lb=fields(raw,'STUDIO_HANAMI_LONG_LEG_BEGIN');le=fields(raw,'STUDIO_HANAMI_LONG_LEG_END')
 commits=fields(raw,'STUDIO_HANAMI_STREAM_BUILD');states=fields(raw,'STUDIO_HANAMI_ASYNC state')
 req(len(lb)==len(le)==len(perf)==50,'Actual scoped native route')
 timings=('wall_ms','engine_dt_ms','game_active_ms','game_wait_ms','game_critical_ms','render_active_ms','render_wait_ms','render_critical_ms','rhi_active_ms','swap_ms','gpu_latest_ms')
 rows=[]
 for r in frame:
  fid,prev,leg=int(r['frame']),int(r['previous']),int(r['leg'])
  req(prev+1==fid and int(lb[leg]['frame'])<=prev<fid<=int(le[leg]['frame']) and (not rows or fid>rows[-1]['frame']),'Actual once per consecutive measured frame interval')
  d={k:float(r[k])for k in timings};req(all(math.isfinite(v) and v>=0 for v in d.values()) and d['wall_ms']>0,'Valid actual timings')
  nearby=[x for x in commits if prev<=int(x['frame'])<=fid]
  latest=[x for x in states if 0<=fid-int(x['frame'])<=120]
  rows.append(dict(d,frame=fid,previous=prev,leg=leg,actual_related_commit=nearby,latest_worker_state=latest[-1]if latest else None))
 for i,L in enumerate(perf):
  x=[r for r in rows if r['leg']==i];req(len(x)==int(L['frames']),'Actual per-leg sample count')
  vals=sorted(r['wall_ms']for r in x);req(abs(vals[len(vals)*95//100]-float(L['p95_ms']))<=.001 and abs(vals[len(vals)*99//100]-float(L['p99_ms']))<=.001,'Actual instrumented wall p95/p99 matches native proof')
 slow=[r for r in rows if r['wall_ms']>16.67]
 return dict(scope='LATEST_ENGINE_PUBLISHED_COUNTERS_NOT_EXACT_GPU_FRAME_ASSOCIATION',actual_frames=len(rows),slow16_67=len(slow),slow20=sum(r['wall_ms']>20 for r in slow),slow50=sum(r['wall_ms']>50 for r in slow),slow_with_actual_related_commit=sum(bool(r['actual_related_commit'])for r in slow),slow_with_queued_worker=sum(bool(r['latest_worker_state'] and (int(r['latest_worker_state']['near_jobs']) or int(r['latest_worker_state']['canopy_jobs'])))for r in slow),slow_rows=slow,release_eligible=False)
