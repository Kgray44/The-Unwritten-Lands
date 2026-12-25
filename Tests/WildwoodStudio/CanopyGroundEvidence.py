"""Actual planned-crown ecological response, not optical canopy or lux evidence."""
import re
from collections import Counter
ROW=r"STUDIO_CANOPY_GROUND_RESPONSE tile=(-?\d+),(-?\d+) light_band=([012]) sampled_mass=(\d+) unplanted_by_rule=(\d+) grass=(\d+) fern=(\d+) flower=(\d+) shrub=(\d+) nettle=(\d+) moss=(\d+) light_min=([.\d]+) light_max=([.\d]+) actual_tile_build=1 optical_cover=0"
def require(ok,msg):
    if not ok:raise ValueError(msg)
def inspect(raw,enabled=True):
    pending={};prior={};events=0;repeat=0
    for line in raw.splitlines():
        m=re.search(ROW,line)
        if "STUDIO_CANOPY_GROUND_RESPONSE" in line:require(enabled and m is not None,"Unexpected/malformed canopy ground evidence")
        if m:
            x,y,band,sampled,unplanted,g,f,flower,shrub,nettle,moss=map(int,m.groups()[:11])
            low,high=map(float,m.groups()[11:]);count=g+f+flower+shrub+nettle+moss;k=(x,y)
            minbound,maxbound=((0.,.28),(.28,.65),(.65,1.))[band]
            require(unplanted<=sampled and g+f+flower<=sampled-unplanted,"Native ground opportunity/count mismatch")
            require((count==0 and low==high==0.) or (count>0 and minbound-1.e-6<=low<=high<=maxbound+1.e-6),"Native crown light band mismatch")
            b=pending.setdefault(k,{});require(band not in b,"Duplicate native crown band")
            b[band]=(sampled,unplanted,g,f,flower,shrub,nettle,moss,low,high)
        route=re.search(r"STUDIO_ART tile=(-?\d+),(-?\d+) canopy=([01]) placements=(\d+)",line)
        if route:
            k=tuple(map(int,route.groups()[:2]));canopy=int(route[3]);total=int(route[4])
            if canopy or not enabled:require(k not in pending,"Crown response leaked into far/disabled layer");continue
            bands=pending.pop(k,None)
            require(bands is not None and set(bands)=={0,1,2},"Missing actual native canopy ground band receipt")
            require(sum(sum(v[2:8]) for v in bands.values())<=total,"Crown response native total exceeds actual tile")
            events+=1
            if k in prior:
                require(prior[k]==bands,"Native stable crown-light response changed on reentry");repeat+=1
            else:prior[k]=bands
    require(not pending,"Incomplete actual canopy response evidence")
    if not enabled:return {"enabled":False}
    require(prior,"No actual canopy response tiles")
    names=("sampled_mass","unplanted_by_rule","grass","fern","flower","shrub","nettle","moss")
    bands={}
    for b,label in enumerate(("dense","transition","open")):
        totals=Counter()
        for v in prior.values():totals.update(dict(zip(names,v[b][:8])))
        bands[label]=dict(totals)
        n=totals["sampled_mass"]
        bands[label]["grass_per_sampled_mass"]=totals["grass"]/n if n else None
        bands[label]["fern_per_sampled_mass"]=totals["fern"]/n if n else None
    return {"status":"ACTUAL_PLANNED_CROWN_GROUND_RESPONSE_PENDING_VISUAL_REVIEW","unique_near_tiles":len(prior),"events":events,"repeat":repeat,"bands":bands,"optical_cover_claim":False,"lux_claim":False,"observed_ratio_confounds":"habitat, physical clearance and tile capacities differ; no controlled monotonicity claim from regional counts","release_eligible":False}
