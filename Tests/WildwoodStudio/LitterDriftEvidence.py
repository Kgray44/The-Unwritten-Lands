"""Exact native registered loose litter geometry; no optical or contact claim."""
import math,re
from collections import Counter
from StudioLifeEvidence import CODES
INSTANCE=r"STUDIO_LITTER_DRIFT_INSTANCE tile=(-?\d+),(-?\d+) id=([0-9a-fA-F]{16}) parent=([0-9a-fA-F]{16}) cluster=([0-9a-fA-F]{16}) niche=(\d+) code=(\d+) source=(\S+) x_m=([+-]?[.\d]+) y_m=([+-]?[.\d]+) scale=([.\d]+) actual_pose=1 native_terrain_support=1 nonblocking=1 loose_owner=1"
TILE=r"STUDIO_LITTER_DRIFT_TILE tile=(-?\d+),(-?\d+) requested=(\d+) planned=(\d+) rejected=(\d+) actual=(\d+) original_planned=(\d+) actual_total=(\d+) cap=96"
def need(ok,text):
    if not ok:raise ValueError(text)
def inspect(text,enabled=True):
    pending={};unique={};ids={};litter={};counts=Counter();visits=0;repeat=0
    for line in text.splitlines():
        i=re.search(INSTANCE,line);t=re.search(TILE,line)
        if "STUDIO_LITTER_DRIFT_" in line:need(enabled and bool(i)!=bool(t),"Unexpected/malformed actual litter drift evidence")
        ordinary=re.search(r"STUDIO_LIFE_TILE tile=(-?\d+),(-?\d+) count=(\d+) planned=(\d+)",line)
        if i:
            x,y=map(int,i.groups()[:2]);identity,parent,cluster=i.groups()[2:5];niche,code=map(int,i.groups()[5:7]);source=i[8];px,py,scale=map(float,i.groups()[8:])
            need(code in (404,405,407,409) and CODES.get(code) and source==f"/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_{CODES[code]}.SM_Litter_{CODES[code]}" and 1<=niche<=3 and .84<=scale<=1.12,"Actual loose source/niche/scale mismatch")
            need(all(int(v,16)>0 for v in (identity,parent,cluster)) and (math.floor(px/16),math.floor(py/16))==(x,y),"Actual signed tile/parent identity mismatch")
            rows=pending.setdefault((x,y),{});need(identity not in rows,"Duplicate actual loose ID in tile");rows[identity]=(parent,cluster,niche,code,source,px,py,scale)
        if t:
            x,y,requested,planned,rejected,actual,original,total=map(int,t.groups());key=(x,y)
            rows=pending.pop(key,{})
            need(key not in litter and requested==planned+rejected and len(rows)==actual<=planned<=30 and original+planned<=96 and actual<=total<=original+planned and len({v[1] for v in rows.values()})<=6,"Actual bounded loose tile/cluster counts invalid")
            state=(requested,planned,rejected,actual,original,total,tuple(sorted(rows.items())))
            if key in unique:
                repeat+=1;need(unique[key]==state,"Actual repeated loose drift identity changed")
            else:
                unique[key]=state
                for identity,v in rows.items():
                    need(identity not in ids,"Cross-tile duplicate loose ID");ids[identity]=v;counts[v[2]]+=1
            litter[key]=(total,original+planned);visits+=1
        if ordinary:
            key=tuple(map(int,ordinary.groups()[:2]));actual,planned=map(int,ordinary.groups()[2:])
            if enabled:need(litter.pop(key,None)==(actual,planned),"Actual original loose owner tile mismatch")
    need(not pending and not litter,"Incomplete native litter drift evidence")
    if not enabled:return {"enabled":False}
    need(visits>0 and ids,"No actual new drift instances")
    return {"status":"ACTUAL_SEATED_LOOSE_LITTER_DRIFTS_PENDING_VISUAL_REVIEW","actual_unique_instances":len(ids),"unique_tiles":len(unique),"events":visits,"repeated":repeat,"actual_niches":dict(counts),"optical_motion":"NOT_RUN","actual_contact":"NOT_RUN","release_eligible":False}
