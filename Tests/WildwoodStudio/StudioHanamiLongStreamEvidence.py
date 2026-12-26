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
def inspect(text,async_enabled,owner_trace=False):
 commit=fields(text,'STUDIO_HANAMI_LONG_COMMIT');end=fields(text,'STUDIO_HANAMI_LONG_PASS')
 req(len(commit)==len(end)==1,'Actual unique long route commit/end required')
 c,e=commit[0],end[0];points=int(c['points']);legs=int(e['legs'])
 prefix=owner_trace and points==51
 lo,hi=((100,120)if prefix else(120,135))if owner_trace else(200,300)
 req(points==legs+1 and legs>=8 and lo<=num(c,'planned_m')<=hi and lo<=num(e,'walked_m')<=hi and .9<=num(e,'walked_m')/num(c,'planned_m')<=1.1 and int(e['owner_events'])>=100 and c['async']==str(int(async_enabled)) and c['capture']==e['capture']=='0' and c['post_commit_relocations']==e['post_commit_relocations']=='0','Actual long route movement and no screenshot/teleport')
 route=fields(text,'STUDIO_MIXED_WALK_POINT');check=fields(text,'STUDIO_HANAMI_LONG_CHECKPOINT');begin=fields(text,'STUDIO_HANAMI_LONG_LEG_BEGIN');stop=fields(text,'STUDIO_HANAMI_LONG_LEG_END');perf=fields(text,'STUDIO_HANAMI_PERF')
 req(len(route)==len(check)==points and len(begin)==len(stop)==len(perf)==legs,'Actual route/checkpoint/timing count')
 if owner_trace:
  tr=fields(text,'STUDIO_HANAMI_OWNER_TRACE_ADMITTED');tp=fields(text,'STUDIO_HANAMI_OWNER_TRACE_POINT')
  req((points==51 if prefix else points==58) and len(tr)==1 and len(tp)==(26 if prefix else 58) and tr[0]['sha1'].lower()==('14417e02bec5f71502fde671b90fcb261f19e45a' if prefix else '1b39ca7af06ef629a6fea4a16c3fb0dd0fdce54e') and tr[0]['historical_play_sample']=='1' and tr[0]['dry_endpoint_route']=='1' and tr[0]['native_corridor_pending']=='1','Exact admitted real owner trace')
  req(all(int(x['index'])==i and .5<=num(x,'source_floor_delta_m')<=1.8 and x['local_m']==route[i]['xy']for i,x in enumerate(tp)),'Exact actual transformed source and route match')
  req(all(int(tp[i]['source_frame'])<int(tp[i+1]['source_frame'])for i in range(len(tp)-1)),'Actual original sample order')
  if prefix:req(tr[0]['native_prefix_backtrack']=='1' and tr[0]['source_points']=='26' and [x['xy']for x in route[26:]]==[x['xy']for x in route[:25]][::-1],'Exact native qualified forward prefix and separately pending reversed replay')

 req([int(x['index']) for x in route]==[int(x['index']) for x in check]==list(range(points)) and [int(x['leg'])for x in begin]==[int(x['leg'])for x in stop]==[int(x['leg'])for x in perf]==list(range(legs)),'Actual ordered continuous route')
 point=lambda x,k:tuple(float(z)for z in x[k].split(','))
 for r,q in zip(route,check):
  req(math.dist(point(r,'xy'),point(q,'xy'))<=.75 and q['actual_ground']=='1' and q['capture']=='0','Actual checkpoint seat')
 for b,z,f in zip(begin,stop,perf):
  req(int(b['frame'])<int(z['frame']) and int(f['frames'])>=10 and int(f['gpu_samples'])>0 and f['capture']=='0','Actual frame windows exclusive of capture')
  req(all(num(f,k)>0 for k in ('wall_fps','one_percent_low_fps','p95_ms','p99_ms','gpu_p50_ms')),'Actual measured timing')
 windows=[(int(b['frame']),int(z['frame']))for b,z in zip(begin,stop)]
 moving=lambda row:any(a<=int(row['frame'])<=b for a,b in windows)
 all_resident=fields(text,'STUDIO_HANAMI_LONG_RESIDENT');resident=[x for x in all_resident if moving(x)]
 req(resident and len({x['focus']for x in resident})>=(4 if prefix else 6),'Actual distinct streamed tiles during walk')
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
 settled={}
 hitches=[]
 if owner_trace:
  for tag,row in (('start',check[0]),('end',check[-1])):
   x,y=point(row,'xy');focus=f'{math.floor(x/16)},{math.floor(y/16)}';frame=int(row['frame'])
   adjacent=[z for z in all_resident if z['focus']==focus and abs(int(z['frame'])-frame)<=60]
   complete=lambda z:all(int(z[k])==0 for k in ('near_missing2','near_missing4','canopy_missing2','canopy_missing14'))
   signature=lambda z:tuple(z[k]for k in ('focus','near2_ids','canopy2_ids','near2_instances','canopy2_instances'))
   candidates=[z for z in adjacent if float(z['speed_cmps'])<5 and complete(z)]
   if prefix and not candidates:
    # Native Stage2 checkpoint runs only after 3 consecutive real <=5cm/s,
    # <=80ms frames. Its exact start/end checkpoint full ring bit is direct
    # evidence; periodic stream samples need not land on the same frame.
    # Retain independent fully resident adjacent samples and prove invariant
    # signed critical IDs/counts across every same-focus sample in the window.
    req(row['full_resident']=='1' and row['actual_ground']=='1' and len(adjacent)>=2 and len({signature(z)for z in adjacent})==1 and all(int(z['near_missing2'])==int(z['canopy_missing2'])==0 for z in adjacent),'Exact native settled full ring and signed adjacent ring mismatch at '+tag)
    candidates=[z for z in adjacent if complete(z) and abs(int(z['frame'])-frame)<=24]
    # The actual stream log is ordered even where retirement omits frame.
    # No near/canopy mutation of any tile in the signed radius2 may occur
    # between the earliest relevant witness, exact checkpoint and last witness.
    lo_token='STUDIO_HANAMI_LONG_RESIDENT frame='+adjacent[0]['frame']+' '
    hi_token='STUDIO_HANAMI_LONG_RESIDENT frame='+adjacent[-1]['frame']+' '
    cp_token='STUDIO_HANAMI_LONG_CHECKPOINT frame='+row['frame']+' '
    req(all(text.count(k)==1 for k in (lo_token,hi_token,cp_token)),'Unique actual ordered witness markers')
    left=min(text.index(lo_token),text.index(cp_token));right=max(text.index(hi_token),text.index(cp_token))
    fxy=tuple(map(int,focus.split(',')))
    mutations=fields(text[left:right],'STUDIO_STREAM_PLAN')+fields(text[left:right],'STUDIO_ART_RETIRE')
    req(all(max(abs(a-b)for a,b in zip(fxy,map(int,z['tile'].split(','))))>2 for z in mutations),'Actual intervening signed critical tile mutation at '+tag)
   req(candidates,'Actual settled same focus full ring missing at '+tag)
   z=min(candidates,key=lambda x:abs(int(x['frame'])-frame))
   settled[tag]={k:z[k]for k in ('focus','near2_ids','canopy2_ids','near2_instances','canopy2_instances')}
  for h in fields(text,'STUDIO_HANAMI_LONG_HITCH'):
   frame=int(h['frame']);prev=int(h['previous']);req(prev<frame and moving(h) and num(h,'wall_ms')>50 and h['over100']==str(int(num(h,'wall_ms')>100)),'Actual hitch wall frame')
   related=[x for x in build if prev<=int(x['frame'])<=frame]
   states=[x for x in state if int(x['frame'])<=frame and frame-int(x['frame'])<=120]
   hitches.append(dict(frame=frame,previous=prev,leg=int(h['leg']),wall_ms=num(h,'wall_ms'),over100=h['over100']=='1',actual_related_native_builds=related,latest_sampled_worker_state=states[-1]if states else None))

 return dict(status='ACTUAL_LONG_HANAMI_STREAM_MEASURED_PENDING_QUALITY_REVIEW',async_enabled=async_enabled,route=[r['xy']for r in route],actual_walked_m=float(e['walked_m']),actual_moving_legs=perf,actual_moving_residency_samples=len(resident),actual_moving_distinct_tiles=len({x['focus']for x in resident}),actual_sampled_unsafe_inner=len(unsafe),unsafe_inner_examples=unsafe[:8],actual_moving_plan_ms=quant([num(p,'game_plan_ms')for p in plans]),actual_moving_pure_ms=quant([num(p,'pure_ms')for p in plans]),actual_moving_tile_ms=quant([num(b,'total_ms')for b in build]),identities={','.join(k):v for k,v in identities.items()},actual_sampled_inner_coverage_pass=not unsafe,actual_owner_trace=owner_trace,actual_native_prefix_backtrack=prefix,actual_settled_critical_tile_identity=settled,actual_frame_hitches=hitches,actual_hitch_over50=len(hitches),actual_hitch_over100=sum(x['over100']for x in hitches),actual_complete_60fps_qualification=False,release_eligible=False)
def compare(control,candidate):
 req(control['route']==candidate['route'] and not control['async_enabled'] and candidate['async_enabled'],'Exact same deterministic long route')
 req(control['actual_owner_trace']==candidate['actual_owner_trace'] and control['actual_native_prefix_backtrack']==candidate['actual_native_prefix_backtrack'],'Same admitted route scope')
 if control['actual_owner_trace']:req(control['actual_settled_critical_tile_identity']==candidate['actual_settled_critical_tile_identity'],'Actual equal settled critical native vegetation IDs/counts at both stops')
 common=set(control['identities'])&set(candidate['identities'])
 req(common and all(control['identities'][k]==candidate['identities'][k]for k in common),'Actual matched native common tile identity/pose unchanged')
 per=[]
 for a,b in zip(control['actual_moving_legs'],candidate['actual_moving_legs']):
  req(a['leg']==b['leg'],'Actual matched leg')
  per.append(dict(leg=int(a['leg']),control_p95=float(a['p95_ms']),candidate_p95=float(b['p95_ms']),control_fps=float(a['wall_fps']),candidate_fps=float(b['wall_fps'])))
 return dict(common_actual_tiles=len(common),control_only=len(set(control['identities'])-common),candidate_only=len(set(candidate['identities'])-common),actual_matched_legs=per,actual_sampled_candidate_inner_coverage_pass=candidate['actual_sampled_inner_coverage_pass'],actual_settled_critical_identity_match=control['actual_owner_trace'],control_hitches_over50=control['actual_hitch_over50'],candidate_hitches_over50=candidate['actual_hitch_over50'],control_hitches_over100=control['actual_hitch_over100'],candidate_hitches_over100=candidate['actual_hitch_over100'],not_full_frame_or_visual_qualification=True,release_eligible=False)
