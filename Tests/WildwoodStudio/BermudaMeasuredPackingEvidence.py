"""Actual role/variant occupancy callback evidence; no density inference.

Use only after original native route/clearance/root/registration gates. A touch
counts an intersected placement inside a candidate callback, not a distinct
candidate. A first-block callback can coincide with exclusive fit rejection.
"""
import re

HEADER=re.compile(r"STUDIO_BERMUDA_PACKING measured_variants=(\d) original_heel_clearance_m=\.025 root_radius_m=\.004 root_residual_m=\.008 far_replacement=0 gameplay_authority=0")
DETAIL=re.compile(r"STUDIO_BERMUDA_CLEARANCE tile=(-?\d+),(-?\d+) lane=(\d+) missing_grass_parent=(\d+) physical=(\d+) other_plant=(\d+) grass_heel=(\d+) interleave_candidates=(\d+) no_owner_mutation=1")
ROLE=re.compile(r"STUDIO_BERMUDA_BLOCK_ROLE tile=(-?\d+),(-?\d+) measured_variants=(\d) role=(\d+) variant=(\d+) physical=(\d+) other=(\d+) heel=(\d+) eligible_touch=(\d+) extended_touch=(\d+) legacy_extended_block=(\d+) touch_is_candidate_total=0 no_owner_mutation=1")


def req(ok,msg):
    if not ok: raise ValueError(msg)


def inspect(raw, measured):
    req("STUDIO_BERMUDA_FAILED" not in raw,"actual Bermuda failed")
    req(HEADER.findall(raw)==[str(int(measured))],"exact actual measured occupancy scope")
    visited=[];current=None
    for line in raw.splitlines():
        m=DETAIL.search(line)
        if m:
            if current is not None: visited.append(current)
            current=(tuple(map(int,m.groups()[:2])), tuple(map(int,m.groups()[2:])), {})
        m=ROLE.search(line)
        if m:
            key=tuple(map(int,m.groups()[:2]));mode,k,v,*counts=map(int,m.groups()[2:])
            req(current is not None and current[0]==key and mode==int(measured),"actual paired tile role row")
            req(0<=k<=23 and 0<=v<=17 and (k,v) not in current[2],"actual unique role/variant row")
            phys,other,heel,eligible,extended,legacy=counts
            req(legacy<=other and legacy<=extended and (not legacy or (not measured and k==5 and 3<=v<=16)),"invalid extended first-block counter")
            req(not (eligible or heel or extended) or (k==5 and 0<=v<=16),"non-grass interleave/heel counter")
            current[2][(k,v)]=counts
    if current is not None: visited.append(current)
    req(visited,"actual clearance role visits required")
    unique={}
    for key,detail,rows in visited:
        sums=[sum(v[j] for v in rows.values()) for j in range(6)]
        req(tuple(sums[:3])==detail[2:5],"actual first-block role count differs from callback totals")
        req(key not in unique or unique[key]==(detail,rows),"actual deterministic tile counts changed")
        unique[key]=(detail,rows)
    by_role={}
    for _,rows in unique.values():
        for key,counts in rows.items():
            total=by_role.setdefault(key,[0]*6)
            for i,n in enumerate(counts): total[i]+=n
    order=("physical","other","heel","eligible_touch","extended_touch","legacy_extended_block")
    return {"measured_variants":bool(measured),"unique_tiles":len(unique),"visits":len(visited),
            "by_role_variant":{f"{k}:{v}":dict(zip(order,counts)) for (k,v),counts in sorted(by_role.items())},
            "first_block_extended_grass":sum(c[5] for c in by_role.values()),
            "touches_are_distinct_candidates":False,"actual_density_measured":False}
