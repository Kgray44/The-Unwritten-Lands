"""Exact actual native moss sprig admission, no optical coverage/physics claim."""
import re
from collections import Counter
from ArtEvidence import source
INSTANCE=r"STUDIO_MOSS_COLONY_INSTANCE tile=(-?\d+),(-?\d+) id=([0-9a-fA-F]{16}) colony=([0-9a-fA-F]{16}) parent=([0-9a-fA-F]{16}) niche=(\d+) variant=(\d+) source=(\S+) scale=([.\d]+) heel_delta_cm=([.\d]+) corner_delta_cm=([.\d]+) native_collision=0 rooted=1 actual_instance=1"
TILE=r"STUDIO_MOSS_COLONY_TILE tile=(-?\d+),(-?\d+) requested=(\d+) accepted=(\d+) rejected=(\d+) bank=(\d+) root=(\d+) deadfall=(\d+) rock=(\d+) ids=([0-9a-fA-F]{16}) max_seat_cm=([.\d]+) actual_tile_build=1"
def require(ok,msg):
    if not ok:raise ValueError(msg)
def inspect(data,enabled=True):
    pending={};batches={};summary=None;unique={};visits=0;repeat=0;ids={};niches=Counter()
    for line in data.splitlines():
        i=re.search(INSTANCE,line);t=re.search(TILE,line)
        if "STUDIO_MOSS_COLONY_" in line:require(enabled and bool(i)!=bool(t),"Unexpected/malformed moss evidence")
        b=re.search(r"STUDIO_ART_BATCH tile=(-?\d+),(-?\d+) role=17 variant=(\d+) source=(\S+) count=(\d+) interaction=1",line)
        route=re.search(r"STUDIO_ART tile=(-?\d+),(-?\d+) canopy=([01]) placements=(\d+)",line)
        if i:
            x,y=list(map(int,i.groups()[:2]));identity,colony,parent=i.groups()[2:5];niche,variant=map(int,i.groups()[5:7]);path=i[8];scale,heel,corner=map(float,i.groups()[8:])
            require(1<=niche<=4 and 0<=variant<12 and path==source(17,variant) and .89<=scale<=1.12 and 0<=heel<=.050001 and 0<=corner<=.900001,"Actual moss source/scale/seat mismatch")
            require(int(identity,16) and int(colony,16) and ((niche==1)==(int(parent,16)==0)),"Actual moss identity/niche parent mismatch")
            k=(x,y);rows=pending.setdefault(k,{})
            require(identity not in rows,"Duplicate actual moss ID in tile")
            rows[identity]=(colony,parent,niche,variant,path,scale)
        if b:
            x,y,variant=map(int,b.groups()[:3]);path=b[4];n=int(b[5]);key=(x,y);rows=batches.setdefault(key,{})
            require(variant not in rows and n>0 and path==source(17,variant),"Actual moss batch source mismatch")
            rows[variant]=n
        if t:
            x,y,requested,accepted,rejected,bank,root,deadfall,rock=map(int,t.groups()[:9]);digest=t[10];seat=float(t[11]);key=(x,y)
            require(summary is None and accepted<=24 and requested==accepted+rejected and accepted==bank+root+deadfall+rock and 0<=seat<=1.500001,"Actual moss tile count/seat mismatch")
            rows=pending.pop(key,{});brows=batches.pop(key,{})
            require(len(rows)==accepted and len({v[0] for v in rows.values()})<=3,"Actual registered moss colony count mismatch")
            require(Counter(v[2] for v in rows.values())==Counter({k:n for k,n in enumerate((0,bank,root,deadfall,rock)) if n}),"Exact actual moss niche counts mismatch")
            variant_counts=Counter(v[3] for v in rows.values())
            require(all(n<=brows.get(v,0) for v,n in variant_counts.items()),"Actual moss colony instance absent from native batch")
            summary=(key,requested,accepted,rejected,digest,tuple(sorted(rows.items())))
        if route:
            key=tuple(map(int,route.groups()[:2]));canopy=int(route[3]);count=int(route[4])
            if canopy or not enabled:
                require(summary is None and not pending,"Moss colony in far/disabled tile")
                batches.pop(key,None)
            else:
                require(summary is not None and summary[0]==key and summary[2]<=count,"Actual near tile moss summary missing")
                visits+=1
                if key in unique:
                    require(unique[key]==summary,"Actual repeated moss colony identity changed");repeat+=1
                else:
                    unique[key]=summary
                    for identity,v in summary[-1]:
                        require(identity not in ids,"Cross-tile duplicate moss ID");ids[identity]=v;niches[v[2]]+=1
                summary=None
    require(not pending and summary is None,"Incomplete actual moss tile")
    if not enabled:return {"enabled":False}
    require(visits>0 and ids,"No actual new moss colony instances")
    return {"status":"ACTUAL_NATIVE_MOSS_GEOMETRY_SEATED_PENDING_VISUAL_REVIEW","unique_tiles":len(unique),"visits":visits,"repeat_visits":repeat,"actual_unique_instances":len(ids),"niches":dict(niches),"requested_unique":sum(s[1] for s in unique.values()),"rejected_unique":sum(s[3] for s in unique.values()),"release_eligible":False,"optical_coverage_claim":False,"rendered_motion_claim":False}
