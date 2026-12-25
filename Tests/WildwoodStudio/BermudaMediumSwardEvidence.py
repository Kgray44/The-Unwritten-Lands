"""Strict actual native medium-sward runtime witness; no optical or FPS inference."""
import math,re
D=r'[-+\d.eE]+'
def req(ok,msg):
    if not ok:raise RuntimeError(msg)
def inspect(raw,route,approval,receipt_sha):
    req('STUDIO_BERMUDA_FAILED' not in raw and 'STUDIO_BERMUDA_MICRO_BEGIN' not in raw and 'STUDIO_BERMUDA_FEATHERED_BEGIN' not in raw and 'STUDIO_OPEN_BLADE_BEGIN' not in raw,'exclusive actual medium source lane')
    begin=re.findall(r'STUDIO_MEDIUM_SWARD_BEGIN source=([a-f0-9]{64}) alternatives=2 near_units=4 near_roots=16384 near_triangles=120000 max_new_fit_per_refresh=1 max_new_draw_per_refresh=1 native_scale=1 original_canonical=1 no_far_replacement=1 optical_cover=0',raw)
    req(begin==[receipt_sha],'exact private medium admission');R=[len(x['roots']) for x in approval['parts']];T=[x['triangles'] for x in approval['parts']]
    buffers={};tiles={};fits={};trans={};active={};unique={};rows=[];stations={};index_dirty=False;index_counts=[];fit_ms=[];register_ms=[];index_ms=[]
    for line in raw.splitlines():
        m=re.search(r'STUDIO_MEDIUM_SWARD_BUFFER variant=(\d+) triangles=(\d+) vertices=(\d+) roots=(\d+) bottoms=(\d+) original_ordinal_denominator=4096 corner_owner=1 uv_error_m=('+D+r') bottom_error_m=('+D+r') actual_cpu_render_buffer=1 source_root_separation_m=.008 optical_motion=0',line)
        if m:
            v,t,n,r,b=map(int,m.groups()[:5]);u,z=map(float,m.groups()[5:]);req(0<=v<2 and v not in buffers and t==T[v] and r==b==R[v] and n>=r and 0<=u<=2.005e-7 and 0<=z<=2.005e-7,'actual complete CPU root/corner/bottom proof');buffers[v]=dict(roots=r,triangles=t,vertices=n,uv_error_m=u,bottom_error_m=z)
        m=re.search(r'STUDIO_MEDIUM_SWARD_DISCOVER tile=(-?\d+),(-?\d+) candidates=(\d+) canonical_neighbors=9 plan_ms=('+D+r') no_owner_mutation=1',line)
        if m:
            k=tuple(map(int,m.groups()[:2]));c=int(m[3]);time=float(m[4]);req(c>=0 and math.isfinite(time) and time>=0 and (k not in tiles or tiles[k]==c),'actual stable cheap signed tile');tiles[k]=c
        m=re.search(r'STUDIO_MEDIUM_SWARD_FIT tile=(-?\d+),(-?\d+) id=([a-f0-9]{16}) variant=(\d+) habitat_rejected=(\d+) fit_rejected=(\d+) clearance_rejected=(\d+) projected_spacing_rejected=(\d+) accepted=(\d+) actual_root_samples=(\d+) fit_ms=('+D+r') native_scale=1',line)
        if m:
            k=tuple(map(int,m.groups()[:2]));ident=m[3];v=int(m[4]);disp=tuple(map(int,m.groups()[4:9]));r=int(m[10]);time=float(m[11]);req(k in tiles and 0<=v<2 and sum(disp)==1 and all(x in (0,1) for x in disp) and r==(2*R[v] if disp[-1] else 0) and math.isfinite(time) and time>=0 and ident!='0000000000000000','actual exclusive physical fit disposition');fit_ms.append(time);q=(k,v,disp);req(ident not in fits or fits[ident]==q,'actual immutable fit cache disposition changed');fits[ident]=q
        m=re.search(r'STUDIO_MEDIUM_SWARD_TRANSFORM id=([a-f0-9]{16}) translation_cm=('+D+r'),('+D+r'),('+D+r') rotation=('+D+r'),('+D+r'),('+D+r'),('+D+r') actual_registered=1 scale=1',line)
        if m:
            i=m[1];v=tuple(map(float,m.groups()[1:]));req(i not in trans and all(math.isfinite(x) for x in v) and abs(sum(x*x for x in v[3:])-1)<=1.e-5,'actual native unit pose');trans[i]=v
        m=re.search(r'STUDIO_MEDIUM_SWARD_INSTANCE tile=(-?\d+),(-?\d+) id=([a-f0-9]{16}) variant=(\d+) x_m=('+D+r') y_m=('+D+r') z_m=('+D+r') yaw=('+D+r') fit_max_m=('+D+r') roots=(\d+) triangles=(\d+) actual_nominal_bottom_rays=(\d+) max_collision_ray_cm=('+D+r') query_hit=0 collision=0 nav=0 overlap=0 scale=1 exact_material=1 registration_ms=('+D+r')',line)
        if m:
            k=tuple(map(int,m.groups()[:2]));i=m[3];v=int(m[4]);x,y,z,yaw,fit=map(float,m.groups()[4:9]);r,t,rays=map(int,m.groups()[9:12]);ray,time=map(float,m.groups()[12:]);req(i in fits and fits[i][0]==k and fits[i][1]==v and fits[i][2][-1]==1 and i in trans and i not in active and k==(math.floor(x/16),math.floor(y/16)) and r==R[v] and t==T[v] and rays==2*r and 0<=fit<=.00800001 and 0<=ray<=1.600001 and math.isfinite(time) and time>=0,'actual exact fit/instance/native root collision proof')
            q=trans.pop(i);req(math.dist(q[:3],(100*x,100*y,100*z))<=.003,'actual component pose equals registered terrain fit');pose=dict(tile=k,variant=v,xy_m=[x,y],z_m=z,yaw=yaw,roots=r,triangles=t,quaternion=q[3:]);req(i not in unique or unique[i]==pose,'actual stable cell changed');unique[i]=pose;active[i]=pose;index_dirty=True;register_ms.append(time)
        m=re.search(r'STUDIO_MEDIUM_SWARD_RETIRE id=([a-f0-9]{16}) variant=(\d+) actual=(\d+)',line)
        if m:
            i=m[1];req(i in active and active[i]['variant']==int(m[2]) and m[3]=='1','actual source component retirement');active.pop(i);index_dirty=True
        m=re.search(r'STUDIO_MEDIUM_SWARD_ROOT_INDEX actual_instances=(\d+) actual_nominal_bottom_points=(\d+) root_separation_m=.008 across_resident_cells=1 actual_instance_transform=1 check_ms=('+D+r')',line)
        if m:
            u,p=map(int,m.groups()[:2]);t=float(m[3]);req(u==len(active) and p==2*sum(x['roots'] for x in active.values()) and math.isfinite(t) and t>=0,'actual projected cross-root index all cells');index_counts.append(p);index_ms.append(t);index_dirty=False
        m=re.search(r'STUDIO_MEDIUM_SWARD_RESIDENCY units=(\d+) roots=(\d+) triangles=(\d+) desired=(\d+) pending=(\d+) new_draws=(\d+) no_owner_mutation=1 optical_cover=0',line)
        if m:
            u,r,t,w,p,n=map(int,m.groups());req(not index_dirty and not trans and u==len(active) and r==sum(x['roots'] for x in active.values()) and t==sum(x['triangles'] for x in active.values()) and u<=w<=4 and p==w-u and r<=16384 and t<=120000 and n in (0,1),'actual residency bounded and independently rooted');rows.append((u,r,t,w,p,n))
        m=re.search(r'STUDIO_CANOPY_TRANSECT_SHOT sample=(\d+) ',line)
        if m:
            i=int(m[1]);req(i==len(stations),'actual station order');xy=tuple(map(float,route['transect']['residents'][i]['xy'].split(',')));req(all(math.dist(x['xy_m'],xy)<=12.25 for x in active.values()),'actual visual cell station residency range');stations[i]=dict(ids=sorted(active),units=len(active),roots=sum(x['roots'] for x in active.values()),triangles=sum(x['triangles'] for x in active.values()))
    req(set(buffers)=={0,1} and tiles and fits and rows and len(stations)==5 and not trans and unique and any(index_counts) and any(x['units']>0 for x in stations.values()),'actual playable positive medium witness incomplete (hold, no inferred cover)')
    def timing(values):
        s=sorted(values);return dict(samples=len(s),median_ms=(s[(len(s)-1)//2]+s[len(s)//2])/2,p95_ms=s[math.ceil(.95*len(s))-1],max_ms=s[-1]) if s else None
    return dict(actual_sources=buffers,actual_unique_cells=len(unique),actual_peak_units=max(x[0] for x in rows),actual_peak_roots=max(x[1] for x in rows),actual_peak_triangles=max(x[2] for x in rows),actual_projected_spacing_rejected=sum(x[2][3] for x in fits.values()),actual_fit_dispositions=[sum(x[2][i] for x in fits.values()) for i in range(5)],actual_root_index_points=sum(index_counts),station=stations,candidates=unique,timing=dict(fit=timing(fit_ms),registration=timing(register_ms),root_index=timing(index_ms)),optical_cover=False,frame_pacing_claim=False)


def search_diagnostics(raw,approval):
    """Actual per-attempt evidence after the reviewed seat-search revision.
    Can describe a native HOLD without inferring positive instances or coverage."""
    roots=[len(p['roots']) for p in approval['parts']]
    discovery=[];attempts=[]
    for line in raw.splitlines():
        if 'STUDIO_MEDIUM_SWARD_DISCOVER ' in line:
            m=re.search(r'candidates=(\d+) canonical_neighbors=9 plan_ms=('+D+r') no_owner_mutation=1 centers=(\d+) habitat_rejected=(\d+) clearance_rejected=(\d+) rim_rejected=(\d+)',line)
            req(m is not None,'exact medium discovery counters missing')
            c=int(m[1]);time=float(m[2]);n,h,b,r=map(int,m.groups()[2:])
            req(n==c+h+b+r and 0<=n<=729 and math.isfinite(time) and time>=0.,'actual medium search partition')
            discovery.append(dict(centers=n,habitat_rejected=h,clearance_rejected=b,rim_rejected=r,candidates=c,plan_ms=time))
        if 'STUDIO_MEDIUM_SWARD_FIT ' in line:
            m=re.search(r'variant=(\d+) habitat_rejected=(\d+) fit_rejected=(\d+) clearance_rejected=(\d+) projected_spacing_rejected=(\d+) accepted=(\d+) actual_root_samples=(\d+) fit_ms=('+D+r') native_scale=1 attempted_root_samples=(\d+) attempted_rim_samples=(\d+) fit_stage=(\d+) residual_low_m=('+D+r') residual_high_m=('+D+r')',line)
            req(m is not None,'actual medium physical fit observations missing')
            v,h,f,c,projection,a,accepted=map(int,m.groups()[:7]);time=float(m[8]);n,r,stage=map(int,m.groups()[8:11]);lo,hi=map(float,m.groups()[11:])
            req(0<=v<len(roots) and sum((h,f,c,projection,a))==1 and all(x in (0,1) for x in (h,f,c,projection,a)) and n<=2*roots[v] and r<=8 and math.isfinite(lo+hi+time) and lo<=0<=hi and time>=0.,'actual attempted root/terrain bounds')
            req((a or projection)==(stage==10) and (not a or accepted==n==2*roots[v]) and (not projection or accepted==0 and n==2*roots[v]) and (stage!=10 or r==8 and hi-lo<=.01600001) and (stage!=9 or hi-lo>.01599999),'actual exact stage and final fit thresholds')
            req(stage in ((1,2) if h else (3,5,6,8,9) if f else (4,7) if c else (10,)),'actual medium disposition/stage')
            attempts.append(dict(variant=v,stage=stage,attempted_root_samples=n,attempted_rim_samples=r,residual_low_m=lo,residual_high_m=hi,fit_ms=time,accepted=bool(a),projection_rejected=bool(projection)))
    req(discovery,'actual medium search evidence incomplete')
    return dict(discovery=discovery,attempts=attempts,totals={k:sum(x[k] for x in discovery) for k in ('centers','habitat_rejected','clearance_rejected','rim_rejected','candidates')},attempted_root_samples=sum(x['attempted_root_samples'] for x in attempts),stage_counts={str(i):sum(x['stage']==i for x in attempts) for i in range(1,11)},optical_cover=False)
