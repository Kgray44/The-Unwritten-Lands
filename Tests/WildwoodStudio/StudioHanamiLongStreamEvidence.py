'''Actual long Hanami timing evidence, no optical/release qualification.'''
import math,re,statistics
def req(ok,m):
 if not ok:raise ValueError(m)
def fields(text,key):
 return [dict(re.findall(r'([a-z_][a-z_0-9]*)=([^ ]+)',x)) for x in re.findall(re.escape(key)+r' (.*)',text)]
def num(x,k):
 z=float(x[k]);req(math.isfinite(z) and z>=0,'Invalid actual numeric '+k);return z
def quant(v):
 return {'count':len(v),'p50':statistics.median(v),'p95':sorted(v)[int((len(v)-1)*.95)],'max':max(v)} if v else None
def inspect(text,async_enabled):
 commit=fields(text,'STUDIO_HANAMI_LONG_COMMIT');end=fields(text,'STUDIO_HANAMI_LONG_PASS')
 req(len(commit)==len(end)==1,'Actual unique long route commit/end required')
 c,e=commit[0],end[0];points=int(c['points']);legs=int(e['legs'])
 req(points==legs+1 and legs>=8 and 200<=num(c,'planned_m')<=300 and 200<=num(e,'walked_m')<=300 and .9<=num(e,'walked_m')/num(c,'planned_m')<=1.1 and int(e['owner_events'])>=100 and c['async']==str(int(async_enabled)) and c['capture']==e['capture']=='0' and c['post_commit_relocations']==e['post_commit_relocations']=='0','Actual long route movement and no screenshot/teleport')
 route=fields(text,'STUDIO_MIXED_WALK_POINT');check=fields(text,'STUDIO_HANAMI_LONG_CHECKPOINT');begin=fields(text,'STUDIO_HANAMI_LONG_LEG_BEGIN');stop=fields(text,'STUDIO_HANAMI_LONG_LEG_END');perf=fields(text,'STUDIO_HANAMI_PERF')
 req(len(route)==len(check)==points and len(begin)==len(stop)==len(perf)==legs,'Actual route/checkpoint/timing count')
 req([int(x['index']) for x in route]==[int(x['index']) for x in check]==list(range(points)) and [int(x['leg'])for x in begin]==[int(x['leg'])for x in stop]==[int(x['leg'])for x in perf]==list(range(legs)),'Actual ordered continuous route')
 point=lambda x,k:tuple(float(z)for z in x[k].split(','))
 for r,q in zip(route,check):
  req(math.dist(point(r,'xy'),point(q,'xy'))<=.75 and q['actual_ground']=='1' and q['capture']=='0','Actual checkpoint seat')
 for b,z,f in zip(begin,stop,perf):
  req(int(b['frame'])<int(z['frame']) and int(f['frames'])>=10 and int(f['gpu_samples'])>0 and f['capture']=='0','Actual frame windows exclusive of capture')
  req(all(num(f,k)>0 for k in ('wall_fps','one_percent_low_fps','p95_ms','p99_ms','gpu_p50_ms')),'Actual measured timing')
 windows=[(int(b['frame']),int(z['frame']))for b,z in zip(begin,stop)]
 moving=lambda row:any(a<=int(row['frame'])<=b for a,b in windows)
 resident=[x for x in fields(text,'STUDIO_HANAMI_LONG_RESIDENT')if moving(x)]
 req(resident and len({x['focus']for x in resident})>=6,'Actual distinct streamed tiles during walk')
 state=[x for x in fields(text,'STUDIO_HANAMI_ASYNC state')if moving(x)]
 plans=[x for x in fields(text,'STUDIO_STREAM_PLAN')if moving(x)]
 build=[x for x in fields(text,'STUDIO_HANAMI_STREAM_BUILD')if moving(x)]
 req(plans and len(plans)==len(build) and all((p['frame'],p['tile'],p['canopy'])==(b['frame'],b['tile'],b['canopy'])for p,b in zip(plans,build)),'Actual native tile build plan identity')
 commits=[x for x in fields(text,'STUDIO_HANAMI_ASYNC commit')if moving(x)]
 if async_enabled:
  req(state and commits and len(commits)==len(plans) and all(x['async']=='1'for x in plans),'Every live actual plan must be async')
  req(all(x['registered']=='1'for x in commits)and all((p['frame'],p['tile'],p['canopy'])==(b['frame'],b['tile'],b['canopy'])for p,b in zip(plans,commits)),'Actual exact worker native registration')
  req(all(int(x['near_jobs'])<=2 and int(x['canopy_jobs'])<=1 and int(x['near_cache'])+int(x['near_jobs'])<=36 and int(x['canopy_cache'])+int(x['canopy_jobs'])<=64 and x['game_plan_fallback']=='0'for x in state),'Actual bounded worker/cache and no sync fallback')
 else:req(not state and not commits and all(x['async']=='0'for x in plans),'Actual legacy control')
 identities={};pending=None
 for line in text.splitlines():
  p=fields(line,'STUDIO_STREAM_PLAN');b=fields(line,'STUDIO_ART_TILE')
  if p:pending=p[0]
  if b and pending:
   row=b[0];req(row['tile']==pending['tile'],'Actual plan registration tile')
   k=(row['tile'],pending['canopy']);val=tuple(row[z]for z in ('ids','pose','instances','tree_collision','physical_scans','rooted'))
   req(k not in identities or identities[k]==val,'Actual native tile re-entry changed stable IDs/pose')
   identities[k]=val;pending=None
 req(identities,'Actual native registered identities')
 unsafe=[x for x in resident if int(x['near_missing2']) or int(x['canopy_missing2'])]
 return dict(status='ACTUAL_LONG_HANAMI_STREAM_MEASURED_PENDING_QUALITY_REVIEW',async_enabled=async_enabled,route=[r['xy']for r in route],actual_walked_m=float(e['walked_m']),actual_moving_legs=perf,actual_moving_residency_samples=len(resident),actual_moving_distinct_tiles=len({x['focus']for x in resident}),actual_sampled_unsafe_inner=len(unsafe),unsafe_inner_examples=unsafe[:8],actual_moving_plan_ms=quant([num(p,'game_plan_ms')for p in plans]),actual_moving_pure_ms=quant([num(p,'pure_ms')for p in plans]),actual_moving_tile_ms=quant([num(b,'total_ms')for b in build]),identities={','.join(k):v for k,v in identities.items()},actual_sampled_inner_coverage_pass=not unsafe,actual_complete_60fps_qualification=False,release_eligible=False)
def compare(control,candidate):
 req(control['route']==candidate['route'] and not control['async_enabled'] and candidate['async_enabled'],'Exact same deterministic long route')
 common=set(control['identities'])&set(candidate['identities'])
 req(common and all(control['identities'][k]==candidate['identities'][k]for k in common),'Actual matched native common tile identity/pose unchanged')
 per=[]
 for a,b in zip(control['actual_moving_legs'],candidate['actual_moving_legs']):
  req(a['leg']==b['leg'],'Actual matched leg')
  per.append(dict(leg=int(a['leg']),control_p95=float(a['p95_ms']),candidate_p95=float(b['p95_ms']),control_fps=float(a['wall_fps']),candidate_fps=float(b['wall_fps'])))
 return dict(common_actual_tiles=len(common),control_only=len(set(control['identities'])-common),candidate_only=len(set(candidate['identities'])-common),actual_matched_legs=per,actual_sampled_candidate_inner_coverage_pass=candidate['actual_sampled_inner_coverage_pass'],not_full_frame_or_visual_qualification=True,release_eligible=False)
