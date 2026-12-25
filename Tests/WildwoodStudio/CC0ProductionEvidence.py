"""Actual signed streamed tile/source/CPD and 2K resource evidence."""
import re,math
from ArtEvidence import source,LIMITS

def inspect(data,stages,visits):
    sources=re.findall(r"STUDIO_CC0_SOURCE role=(\d+) variant=(\d+) source=(\S+) width_m=([.\d]+) depth_m=([.\d]+) height_m=([.\d]+)",data)
    exact={(r,v) for r in range(14,20) for v in range(LIMITS[r])}
    if len(sources)!=28*visits:raise ValueError("Actual all 28 source admission missing")
    measured={}
    for r,v,path,*bounds in sources:
        key=(int(r),int(v));dims=tuple(map(float,bounds))
        if key not in exact or path!=source(*key) or min(dims)<=0 or (key in measured and measured[key]!=dims):raise ValueError("Actual CC0 source bounds/path mismatch")
        measured[key]=dims
    if set(measured)!=exact:raise ValueError("Actual CC0 source variant missing")
    batches=re.findall(r"STUDIO_ART_BATCH tile=(-?\d+),(-?\d+) role=(1[4-9]) variant=(\d+) source=(\S+) count=(\d+) interaction=(\d+)",data)
    rooted=re.findall(r"STUDIO_CC0_ROOTED_BATCH role=(\d+) variant=(\d+) count=(\d+) heel_z=(-?[.\d]+) height=([.\d]+) heel_x=(-?[.\d]+) heel_y=(-?[.\d]+) wpo=1",data)
    expected=[(r,v,n) for x,y,r,v,p,n,c in batches if int(r)<=17]
    if [(r,v,n) for r,v,n,*_ in rooted]!=expected:raise ValueError("Actual native rooted CPD batch association missing")
    for role,variant,count,*values in rooted:
        k=(int(role),int(variant));metrics=tuple(map(float,values))
        if k not in measured or any(not math.isfinite(x) for x in metrics) or abs(metrics[1]-.01*0-100*measured[k][2])>.2:raise ValueError("Actual rooted live geometry height mismatch")
    tiles=re.findall(r"STUDIO_CC0_TILE tile=(-?\d+),(-?\d+) shrub_middle=(\d+) shrub_fringe=(\d+) nettle=(\d+) moss=(\d+) deadfall=(\d+) root=(\d+) requested=(\d+) budget_rejected=(\d+)",data)
    near=re.findall(r"STUDIO_ART tile=(-?\d+),(-?\d+) canopy=0 placements=(\d+)",data)
    if not tiles or len(tiles)!=len(near):raise ValueError("Every actual near tile must record CC0 production")
    unique={}
    for tile,actual in zip(tiles,near):
        k=tuple(map(int,tile[:2]));values=tuple(map(int,tile[2:]))
        if k!=tuple(map(int,actual[:2])) or sum(values[:6])>int(actual[2]) or sum(values[:4])+values[7]!=values[6]:raise ValueError("Actual signed tile role/optional budget differs")
        if k in unique and unique[k]!=values:raise ValueError("CC0 tile reentry changes deterministic counts")
        unique[k]=values
    totals=[sum(row[i] for row in unique.values()) for i in range(8)]
    if not totals[0] or not totals[1] or not totals[2] or not totals[3]:raise ValueError("Actual mixed matrix absent")
    evidence={}
    for stage in stages:
        rows=re.findall(r"STUDIO_CC0_PRODUCTION_TEXTURE stage="+stage+r" path=(\S+) bound=([01]) default=([01]) platform=(\d+)x(\d+) resident=(\d+) available=(\d+) ready=([01])",data)
        summary=re.findall(r"STUDIO_CC0_PRODUCTION_TEXTURES stage="+stage+r" materials=(\d+) source=(\d+) ready=(\d+) full_2k=([01])",data)
        if len(rows)!=22 or len({r[0] for r in rows})!=22 or len(summary)!=1:raise ValueError("Actual native 22 texture resources missing: "+stage)
        if "Cold" not in stage and (summary[0]!=("6","22","22","1") or any(r[1:5]!=("1","0","2048","2048") or int(r[5])<=0 or r[5]!=r[6] or r[7]!="1" for r in rows)):raise ValueError("Actual full 2K production palette not resident: "+stage)
        evidence[stage]={"rows":rows,"summary":summary[0]}
    names=("shrubs","fringe","nettle","moss","deadfall","root","optional_requested","optional_rejected")
    return {"actual_native_sources":len(measured),"unique_signed_near_tiles":len(unique),"actual_counts":dict(zip(names,totals)),"actual_rooted_batches":len(rooted),"actual_texture_stages":evidence,"all_roles_observed":all(totals[:6]),"optical_motion_claim":False,"full_world_visual_coverage_claim":False,"visual_review_required":True}
