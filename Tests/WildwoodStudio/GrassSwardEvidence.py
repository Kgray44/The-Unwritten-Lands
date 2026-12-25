"""Real registered bounded near sward, distinct from ordinary ground mass and optical cover."""
import re,math
from ArtEvidence import source
BATCH=r"STUDIO_GRASS_SWARD_BATCH tile=(-?\d+),(-?\d+) role=5 variant=(\d+) source=(\S+) count=(\d+) interaction=1 start_cull_cm=1100 end_cull_cm=2300 actual_registered=1"
TILE=r"STUDIO_GRASS_SWARD_TILE tile=(-?\d+),(-?\d+) tier=(\d+) target=(\d+) requested=(\d+) actual=(\d+) parents=(\d+) suitable_m2=([.\d]+) ellipse_sum_m2=([.\d]+) ordinary=(\d+) total=(\d+) cap=(\d+) actual_tile_build=1 optical_cover=0"
ROUTE=r"STUDIO_ART tile=(-?\d+),(-?\d+) canopy=([01]) placements=(\d+)"
def require(ok,why):
    if not ok:raise ValueError(why)
def inspect(raw,tier=0):
    require(tier in (0,1,2),'Invalid sward trial tier')
    batches={};pending={};prior={};events=0;repeat=0;cap={0:0,1:64,2:256}[tier]
    for line in raw.splitlines():
        b=re.search(BATCH,line);t=re.search(TILE,line);r=re.search(ROUTE,line)
        if 'STUDIO_GRASS_SWARD_' in line:require(tier and bool(b)!=bool(t),'Unexpected or malformed sward evidence')
        if b:
            k=tuple(map(int,b.groups()[:2]));v=int(b[3]);n=int(b[5]);rows=batches.setdefault(k,{})
            require(v in range(3) and b[4]==source(5,v) and 0<n<=cap and v not in rows,'Wrong exact grass source or duplicate native batch');rows[v]=n
        if t:
            k=tuple(map(int,t.groups()[:2]));tt,target,requested,actual,parents=map(int,t.groups()[2:7]);area,ellipse=map(float,t.groups()[7:9]);ordinary,total,limit=map(int,t.groups()[9:12]);rows=batches.pop(k,{})
            require(tt==tier and actual==sum(rows.values()) and actual<=target<=cap and actual<=requested and limit==cap and total==ordinary+actual and 0<=ordinary<=320 and 0<=parents<=actual and (not actual or parents>0) and 0<=area<=256 and math.isfinite(ellipse) and (0<ellipse<=actual*.25 if actual else ellipse==0) and k not in pending,'Native sward exact count/area/cap mismatch')
            pending[k]=(target,requested,actual,parents,area,ellipse,ordinary,total,tuple(sorted(rows.items())))
        if r:
            k=tuple(map(int,r.groups()[:2]));far=int(r[3]);total=int(r[4]);
            if far or not tier:require(k not in pending and total<=320,'Sward leaked into far/ordinary tile');continue
            value=pending.pop(k,None);require(value is not None and value[7]==total,'Missing actual sward near-tile proof');events+=1
            if k in prior:require(prior[k]==value,'Sward tile changes on re-entry');repeat+=1
            else:prior[k]=value
    require(not pending and not batches,'Incomplete native sward evidence')
    if not tier:return {'enabled':False}
    require(prior and any(v[2]>0 for v in prior.values()),'No actual sward children')
    return {'status':'ACTUAL_ROOTED_SWARD_PENDING_VISUAL_PERFORMANCE_REVIEW','tier':tier,'unique_near_tiles':len(prior),'active_tiles':sum(v[2]>0 for v in prior.values()),'events':events,'repeats':repeat,'actual_unique_children':sum(v[2] for v in prior.values()),'suitable_area_m2':sum(v[4] for v in prior.values()),'ellipse_sum_m2':sum(v[5] for v in prior.values()),'optical_cover_claim':False,'release_eligible':False}