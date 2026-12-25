"""Actual Studio stream scheduling diagnostic parser. No release acceptance.
Never infer coverage from a planned tile: require actual registration/IDs.
"""
import math,re,statistics

def req(ok,msg):
    if not ok:raise ValueError(msg)

def fields(line,key):
    match=re.search(r'\b'+re.escape(key)+r' (.+)$',line)
    if not match:return None
    return dict(re.findall(r'([a-z_][a-z_0-9]*)=([^ ]+)',match.group(1)))

def num(row,name):
    v=float(row[name]);req(math.isfinite(v) and v>=0,'Invalid measured stream '+name);return v

def q(values,p): return sorted(values)[int((len(values)-1)*p)] if values else None

def inspect(text,prefetch,windows):
    slices=[];tiles=[];current=None;consumes=[];retired=[]
    for line in text.splitlines():
        plan=fields(line,'STUDIO_STREAM_PLAN');built=fields(line,'STUDIO_ART_TILE');register=fields(line,'STUDIO_STREAM_REGISTER')
        consume=fields(line,'STUDIO_STREAM_CONSUME');row=fields(line,'STUDIO_STREAM_SLICE');retire=fields(line,'STUDIO_ART_RETIRE')
        if plan:
            req(current is None,'Previous planned tile never committed actual registration');current={'plan':plan}
        if current and built:
            req('built' not in current and built['tile']==current['plan']['tile'],'Actual tile identity mismatch');current['built']=built
        if register:
            req(current and current.get('built') and all(register[k]==current['plan'][k] for k in ('frame','tile','canopy')),'Native registration lacked actual plan/build/identity')
            req(num(register,'ms')<=num(register,'total_game_ms')+.001,'Invalid registration timing');current['register']=register;tiles.append(current);current=None
        if consume:consumes.append(consume)
        if row:
            req(row['prefetch']==str(int(prefetch)) and int(row['queue']) in (0,1) and int(row['action']) in range(5),'Unexpected actual scheduler configuration')
            req(all(int(row[k])>=0 for k in ('missing_near4','missing_canopy8','missing_canopy14','issued','consumed','discarded','fallback')),'Invalid live coverage/count')
            if slices:
                req(int(row['frame'])>int(slices[-1]['frame']) and all(int(row[k])>=int(slices[-1][k]) for k in ('issued','consumed','discarded','fallback')),'Nonmonotonic actual stream receipt')
            slices.append(row)
        if retire:retired.append(retire)
    req(current is None and slices and tiles,'Incomplete actual stream evidence')
    used=[x for x in tiles if x['plan']['async']=='1'];req(prefetch or not used,'Baseline unexpectedly received worker results')
    req(not prefetch or used,'Candidate did not actually consume a plan')
    req({(x['plan']['frame'],x['plan']['tile']) for x in used}=={(x['frame'],x['tile']) for x in consumes},'Actual prepared consumption receipts mismatch')
    bykey={}
    for x in tiles:
        p,b=x['plan'],x['built'];key=(p['tile'],p['canopy']);identity=(b['pose'],b['ids'],b['instances'],b['tree_collision'],b['physical_scans'])
        if key in bykey:req(bykey[key]==identity,'Stable same tile reentry changed')
        bykey[key]=identity
    result={}
    for phase,(first,last) in windows.items():
        active=[x for x in slices if first<=int(x['frame'])<=last];committed=[x for x in tiles if first<=int(x['plan']['frame'])<=last]
        req(active,'No actual phase stream observations')
        def quant(values):return {'p50':q(values,.5),'p95':q(values,.95),'max':max(values) if values else None}
        result[phase]={'slice_count':len(active),'committed_tiles':len(committed),'actual_async_tiles':sum(x['plan']['async']=='1' for x in committed),
            'slice_ms':quant([num(x,'ms') for x in active]),'pure_ms':quant([num(x['plan'],'pure_ms') for x in committed]),
            'game_plan_ms':quant([num(x['plan'],'game_plan_ms') for x in committed]),'register_ms':quant([num(x['register'],'ms') for x in committed]),
            'total_game_ms':quant([num(x['register'],'total_game_ms') for x in committed]),'coverage':{k:quant([num(x,k) for x in active]) for k in ('missing_near4','missing_canopy8','missing_canopy14')}}
    return {'status':'ACTUAL_NATIVE_STREAM_MEASURED_PENDING_MATCHED_VISUAL_REVIEW','release_eligible':False,'phases':result,'tiles':{','.join(k):v for k,v in bykey.items()},'actual_retirement_records':len(retired),'actual_consumed':len(used),'actual_last_slice':slices[-1]}

def compare_identity(a,b):
    common=set(a['tiles'])&set(b['tiles']);req(common,'No shared actual tiles')
    req(all(a['tiles'][k]==b['tiles'][k] for k in common),'Native tile IDs or poses/collision changed')
    return {'common_actual_registered_tiles':len(common),'baseline_only':len(set(a['tiles'])-common),'candidate_only':len(set(b['tiles'])-common),'pending_matched_camera_path_and_coverage_review':True,'release_eligible':False}
