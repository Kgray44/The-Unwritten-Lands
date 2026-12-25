"""Strict registered native conforming-sward readback; optical acceptance separate."""
import math,re
D=r'[-+\d.eE]+'
def req(ok,msg):
    if not ok:raise RuntimeError(msg)
def inspect(raw,route,approval,receipt_sha):
    req('STUDIO_BERMUDA_FAILED' not in raw and 'STUDIO_MEDIUM_SWARD_BEGIN' not in raw and 'STUDIO_BERMUDA_MICRO_BEGIN' not in raw and 'STUDIO_OPEN_BLADE_BEGIN' not in raw,'exclusive actual conforming lane')
    begins=re.findall(r'STUDIO_CONFORMING_SWARD_BEGIN source=([a-f0-9]{64}) alternatives=2 near_units=4 near_roots=16384 near_triangles=120000 max_new_fit_per_refresh=1 max_new_draw_per_refresh=1 native_scale=1 original_canonical=1 no_far_replacement=1 optical_motion=0',raw)
    req(begins==[receipt_sha],'exact actual source approval')
    sizes=[len(p['roots']) for p in approval['parts']];triangles=[p['triangles'] for p in approval['parts']]
    sources={};plans={};layout={};attributes={};components=set();pending={};active={};all_ids=set();stations={};dirty=False;rows=[];fits=[];draw=[];index=[]
    for line in raw.splitlines():
        m=re.search(r'STUDIO_CONFORMING_SWARD_SOURCE variant=(\d+) roots=(\d+) triangles=(\d+) vertices=(\d+) exact_corner_owner=1 source_uv0=1 source_uv1_uv2=1 source_basis_color=1',line)
        if m:
            v,n,t,b=map(int,m.groups());req(v in (0,1) and v not in sources and n==sizes[v] and t==triangles[v] and b>=n,'exact source native corner owner');sources[v]=(n,t,b)
        m=re.search(r'STUDIO_CONFORMING_SWARD_PLAN tile=(-?\d+),(-?\d+) id=([a-f0-9]{16}) variant=(\d+) source_roots=(\d+) accepted=(\d+) triangles=(\d+) habitat_rejected=(\d+) clearance_rejected=(\d+) nominal_residual_rejected=(\d+) spacing_rejected=(\d+) budget_rejected=(\d+) plan_ms=('+D+r') native_scale=1',line)
        if m:
            x,y=int(m[1]),int(m[2]);i=m[3];v,n,a,t,*reject=map(int,m.groups()[3:12]);time=float(m[13]);req(v in (0,1) and n==sizes[v] and a+sum(reject)==n and (a==0 and t==0 or 8*a<=t<=24*a) and t<=triangles[v] and i not in active and math.isfinite(time) and time>=0,'actual complete blade plan/partition')
            plans[i]=(x,y,v,a,t);fits.append(time)
        m=re.search(r'STUDIO_CONFORMING_SWARD_COMPONENT id=([a-f0-9]{16}) registered=1 exact_mesh=1 exact_material=1 collision=0 nav=0 overlap=0 pawn_response=0 visibility_response=0 scale_unit=1 rotation_identity=1 origin_exact=1 origin_error_cm=('+D+r')',line)
        if m:
            i=m[1];req(i in plans and i not in active and 0<=float(m[2])<=.00100001,'actual conforming registered component authority');components.add(i)
        m=re.search(r'STUDIO_CONFORMING_SWARD_BUFFER_LAYOUT id=([a-f0-9]{16}) cpu_art=1 cpu_pos=1 cpu_uv=1 cpu_index=1 full_uv=1 high_basis=1 native_uv_channels=8 expected_uv_channels=8 uv_vertices=(\d+) pos_vertices=(\d+) color_vertices=(\d+) color_data=1 expected_vertices=(\d+) triangles=(\d+) expected_triangles=(\d+) sections=1',line)
        if m:
            i=m[1];uv,pos,color,expected,t,expected_t=map(int,m.groups()[1:]);req(i in components and i not in active and uv==pos==expected and color in (0,pos) and t==expected_t==plans[i][4],'actual exact UE5.9 native eight-channel layout');layout[i]=pos
        m=re.search(r'STUDIO_CONFORMING_SWARD_BUFFER_ATTRIBUTES id=([a-f0-9]{16}) source_uv_channels=3 native_uv_channels=8 padding_zero=1 exact_indices=1 exact_colors_sign=1 exact_root_uv=1 pos_error_cm=('+D+r') uv_error=('+D+r') basis_error=('+D+r') pass=1',line)
        if m:
            i=m[1];p,u,b=map(float,m.groups()[1:]);req(i in layout and i not in active and 0<=p<=.002000001 and 0<=u<=2.001e-6 and 0<=b<=.004000001,'actual native extra UVs zero and original attrs exact');attributes[i]=(p,u,b)
        m=re.search(r'STUDIO_CONFORMING_SWARD_ROOT id=([a-f0-9]{16}) ordinal=(\d+) nominal_m=('+D+r'),('+D+r') bottom_m=('+D+r'),('+D+r'),('+D+r') nominal_residual_m=('+D+r') actual_mesh_buffer=1 actual_rays=2',line)
        if m:
            i=m[1];o=int(m[2]);nx,ny,bx,by,bz,res=map(float,m.groups()[2:]);req(i in attributes and i not in active and o in range(sizes[plans[i][2]]) and all(map(math.isfinite,(nx,ny,bx,by,bz,res))) and 0<=res<=.008000001 and math.dist((nx,ny),(bx,by))<=.028251001,'actual exact source ordinal and physical bottom')
            batch=pending.setdefault(i,{});req(o not in batch,'duplicate actual original root ordinal');batch[o]=(nx,ny,bx,by,bz)
        m=re.search(r'STUDIO_CONFORMING_SWARD_INSTANCE id=([a-f0-9]{16}) tile=(-?\d+),(-?\d+) center_m=('+D+r'),('+D+r') roots=(\d+) triangles=(\d+) vertices=(\d+) actual_nominal_bottom_rays=(\d+) bottom_error_cm=('+D+r') nominal_error_cm=('+D+r') pos_error_cm=('+D+r') uv_error=('+D+r') basis_error=('+D+r') full_precision_uv=1 high_precision_basis=1 actual_registered=1 exact_material=1 query_hit=0 collision=0 nav=0 overlap=0 native_scale=1 registration_ms=('+D+r')',line)
        if m:
            i=m[1];x,y=int(m[2]),int(m[3]);cx,cy=float(m[4]),float(m[5]);n,t,b,rays=map(int,m.groups()[5:9]);bottom,nominal,pos,uv,basis,time=map(float,m.groups()[9:]);req(i in pending and i in attributes and i not in active and b==layout[i] and (pos,uv,basis)==attributes[i] and plans[i][:2]==(x,y) and plans[i][3:]==(n,t) and n==len(pending[i]) and rays==2*n and b>=n and (math.floor(cx/16),math.floor(cy/16))==(x,y) and all(math.isfinite(v) and v>=0 for v in (bottom,nominal,pos,uv,basis,time)) and bottom<=1.6000001 and nominal<=1.6000001 and pos<=.002000001 and uv<=2.001e-6 and basis<=.004000001,'actual registered full precision source and real rays')
            active[i]=dict(center=(cx,cy),roots=pending.pop(i),triangles=t);all_ids.add(i);draw.append(time);dirty=True
        m=re.search(r'STUDIO_CONFORMING_SWARD_RETIRE id=([a-f0-9]{16}) roots=(\d+) triangles=(\d+) actual=(\d+)',line)
        if m:
            i=m[1];req(i in active and m[4]=='1' and len(active[i]['roots'])==int(m[2]) and active[i]['triangles']==int(m[3]),'actual component retirement');active.pop(i);dirty=True
        m=re.search(r'STUDIO_CONFORMING_SWARD_ROOT_INDEX instances=(\d+) actual_nominal_bottom_points=(\d+) root_separation_m=.008 registered_render_buffer=1 check_ms=('+D+r')',line)
        if m:
            a,b=int(m[1]),int(m[2]);time=float(m[3]);req(a==len(active) and b==2*sum(len(x['roots']) for x in active.values()) and math.isfinite(time) and time>=0,'actual committed cross-root index')
            # Independently verify all actual reported nominal/bottom roots, not only native counters.
            cells={}
            for i,x in active.items():
                for o,(nx,ny,bx,by,_) in x['roots'].items():
                    pair=((nx,ny),(bx,by))
                    for point in pair:
                        q=tuple(math.floor(v/.008) for v in point)
                        for dx in (-1,0,1):
                            for dy in (-1,0,1):
                                for prev in cells.get((q[0]+dx,q[1]+dy),()):
                                    req(math.dist(point,prev)>=.007999998,'actual independent projected root spacing')
                    for point in pair:
                        q=tuple(math.floor(v/.008) for v in point);cells.setdefault(q,[]).append(point)
            dirty=False;index.append(time)
        m=re.search(r'STUDIO_CONFORMING_SWARD_RESIDENCY units=(\d+) roots=(\d+) triangles=(\d+) no_owner_mutation=1 optical_motion=0',line)
        if m:
            u,n,t=map(int,m.groups());req(not dirty and not pending and u==len(active)<=4 and n==sum(len(x['roots']) for x in active.values())<=16384 and t==sum(x['triangles'] for x in active.values())<=120000,'actual coherent resident caps');rows.append((u,n,t))
        m=re.search(r'STUDIO_CANOPY_TRANSECT_SHOT sample=(\d+) ',line)
        if m:
            i=int(m[1]);req(i==len(stations),'actual station order');xy=tuple(map(float,route['transect']['residents'][i]['xy'].split(',')));req(all(math.dist(x['center'],xy)<=12.25 for x in active.values()),'actual near component range');stations[i]=dict(ids=sorted(active),units=len(active),roots=sum(len(x['roots']) for x in active.values()),triangles=sum(x['triangles'] for x in active.values()))
    req(set(sources)=={0,1} and rows and plans and all_ids and index and len(stations)==5 and any(x['roots'] for x in stations.values()) and not pending,'actual positive conforming witness incomplete')
    def timing(v):
        a=sorted(v);return dict(samples=len(a),p95_ms=a[math.ceil(.95*len(a))-1],max_ms=a[-1])
    return dict(actual_source=sources,native_uv_channels=8,source_uv_channels=3,actual_extra_uv_padding_zero=True,actual_unique_clusters=len(all_ids),peak_units=max(x[0] for x in rows),peak_roots=max(x[1] for x in rows),peak_triangles=max(x[2] for x in rows),station=stations,timing=dict(plan=timing(fits),registration=timing(draw),root_index=timing(index)),optical_motion=False,visual_acceptance=False)
