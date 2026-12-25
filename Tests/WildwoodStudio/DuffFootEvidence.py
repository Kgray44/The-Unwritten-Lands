"""Actual log join only. Synthetic fixtures test rejection; not native evidence."""
import math,re
D=r'[-+\d.eE]+'

def require(ok,why):
    if not ok: raise RuntimeError(why)

def inspect(raw):
    registered={}; targets={}; input_rows={}; moves=[]; settles=[]; soles={}; walks={}; complete=None; local_pass=None
    for n,line in enumerate(raw.splitlines()):
        if 'STUDIO_COVERAGE FAIL ' in line:raise RuntimeError('actual route failed')
        if 'STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6' in line:local_pass=n
        m=re.search(r'STUDIO_DUFF_FOOT_REGISTER group=(\d+) index=(\d+) id=([a-f0-9]{16}) bed=([a-f0-9]{16}) code=(\d+) exact_ordered_pose=1',line)
        if m:
            key=tuple(map(int,m.groups()[:2]));v=(m[3],m[4],int(m[5]));require(v[2] in (401,402,403,406,410) and int(v[0],16)>0 and int(v[1],16)>0,'actual source registration');registered[key]=(v,n)
        m=re.search(r'STUDIO_DUFF_FOOT_TARGET attempt=(\d+) group=(\d+) index=(\d+) .*dry_capsule=1 required_cm=('+D+r') samples=(\d+) no_relocation=1',line)
        if m:
            a,g,i=map(int,m.groups()[:3]);key=(g,i);require(a==len(targets)+1 and key in registered and local_pass is not None and local_pass<n and float(m[4])>0 and int(m[5])>0,'actual preselected registered target after six corridors');targets[a]=(key,registered[key][0],n)
        m=re.search(r'STUDIO_DUFF_FOOT_INPUT attempt=(\d+) group=(\d+) index=(\d+) normal_w=1',line)
        if m:
            a,g,i=map(int,m.groups());require(a in targets and targets[a][0]==(g,i) and a not in input_rows,'normal W target');input_rows[a]=n
        m=re.search(r'STUDIO_DUFF_FOOT_MOVE group=(\d+) index=(\d+) id=([a-f0-9]{16}) bed=([a-f0-9]{16}) code=(\d+) serial=(\d+) actual_sole=1 sole_cm=('+D+r'),('+D+r'),('+D+r') distance_cm=('+D+r') speed=('+D+r') proxy_registered=1 source_hidden=1 exact_mesh_material=1 collision=0',line)
        if m:
            key=tuple(map(int,m.groups()[:2]));v=(m[3],m[4],int(m[5]));serial=int(m[6]);coords=tuple(map(float,m.groups()[6:9]));distance,speed=map(float,m.groups()[9:]);require(key in registered and registered[key][0]==v and all(math.isfinite(x) for x in coords) and 0<=distance<=27.0001 and speed>=0,'actual new-source contact');moves.append((key,v,serial,distance,speed,n))
        m=re.search(r'STUDIO_LIFE_SOLE serial=(\d+) side=\d+ physical=1 speed=('+D+r') landing=('+D+r')',line)
        if m:soles.setdefault(int(m[1]),[]).append((n,float(m[2]),float(m[3])))
        m=re.search(r'STUDIO_DUFF_FOOT_SETTLE group=(\d+) index=(\d+) id=([a-f0-9]{16}) bed=([a-f0-9]{16}) code=(\d+) actual_original=(\d+) end_delta_cm=('+D+r') peak_actual_proxy_cm=('+D+r') qualified=(\d+)',line)
        if m:
            key=tuple(map(int,m.groups()[:2]));v=(m[3],m[4],int(m[5]));original=int(m[6]);delta,peak=map(float,m.groups()[6:8]);q=int(m[9]);require(q in (0,1) and (not q or original==1 and delta>.05 and peak>.05),'actual restored transform/proxy displacement');settles.append((key,v,delta,peak,q,n))
        m=re.search(r'STUDIO_DUFF_FOOT_WALK attempt=(\d+) group=(\d+) index=(\d+) actual_walk_cm=('+D+r') grounded=(\d+) selected_id_settled=(\d+) actual_input=1 no_relocation=1',line)
        if m:
            a,g,i=map(int,m.groups()[:3]);d=float(m[4]);require(a in input_rows and targets[a][0]==(g,i) and d>=60 and m[5]=='1','actual completed targeted ground walk');walks[a]=(n,d,m[6]=='1')
        m=re.search(r'STUDIO_DUFF_FOOT_COMPLETE attempts=(\d+) target_actual_settled=1 no_relocation=1 actual_input=1 visual_review_pending=1',line)
        if m:require(complete is None,'single actual terminal');complete=int(m[1])
    require(complete is not None and complete in walks and walks[complete][2] and len(targets)==len(input_rows)==len(walks)==complete,'actual bounded targeted result')
    key,v,_=targets[complete];start=input_rows[complete];end=walks[complete][0]
    for k,mv,serial,distance,speed,idx in moves:
        if k!=key or mv!=v or not start<idx<end:continue
        actual_sole=next((s for s in soles.get(serial,[]) if idx<s[0]<end and abs(speed-s[1])<=.001 and (s[1]>=65 or s[2]>=140)),None)
        if not actual_sole:continue
        for k2,sv,delta,peak,q,settle_idx in settles:
            if k2==key and sv==v and q and actual_sole[0]<settle_idx<end:
                return dict(actual_target=key,stable_id=v[0],bed_id=v[1],code=v[2],sole_serial=serial,sole_distance_cm=distance,actual_proxy_peak_cm=peak,actual_settled_delta_cm=delta,actual_walk_cm=walks[complete][1],attempts=complete,visual_acceptance=False,new_twig_fracture=False)
    raise RuntimeError('target must join actual new source register, normal W, physical sole, live proxy and exact settled transform in order')
