"""Private actual CC0 appearance/contact/resource proof, not global admission."""
import re,math

def inspect(data,transfer,stages=("ArrivalCold","ArrivalSettled","ReentryCold","ReentrySettled")):
    if "STUDIO_CC0_TRIAL rejected" in data:raise ValueError("Actual CC0 source or physical seat refused")
    begins=re.findall(r"STUDIO_CC0_TRIAL_BEGIN transfer=([a-f0-9]{64}) actual=(\d+) lod0_sources=28 alternate_lod_excluded=3 textures=22",data)
    if begins!=[(transfer,"40"),(transfer,"40")]:raise ValueError("Exact real 28-source/40-placement two-visit trial missing")
    items=re.findall(r"STUDIO_CC0_TRIAL_ITEM id=(\S+) node=(\S+) repeat=(\d+) mesh=(\S+) material=(\S+) native_scale=1 collision=0 wpo=([01]) seat_error_cm=([.\d]+) parent=([a-f0-9]+) parent_source=(\S+)",data)
    if len(items)!=80 or [r[:6]+r[7:] for r in items[:40]]!=[r[:6]+r[7:] for r in items[40:]]:raise ValueError("Native trial placements differ between visits")
    rows=items[:40];unique={(r[0],r[1]) for r in rows}
    candidates={(r[1],r[2]) for r in rows}
    if len(unique)!=28 or len(candidates)!=40:raise ValueError("Actual LOD0 source/placement identities missing")
    role_counts={}
    for role,node,repeat,mesh,material,wpo,seat,parent,parent_source in rows:
        role_counts[role]=role_counts.get(role,0)+1
        living=role not in ("dead_tree_trunk_02","root_cluster_01")
        if int(wpo)!=int(living) or float(seat)>.8 or not mesh.startswith("/Game/Foundry/StudioCC0/"+role+"/") or not material.startswith("/Game/Foundry/StudioCC0/"+role+"/"):
            raise ValueError("Actual CC0 mesh material, rooted WPO or physical seat invalid")
        if role in ("dead_tree_trunk_02","root_cluster_01","moss_01") and (int(parent,16)==0 or parent_source=="none"):
            raise ValueError("Actual parent-root/deadwood seat association missing")
    if role_counts!={"dead_tree_trunk_02":1,"root_cluster_01":1,"shrub_02":16,"shrub_04":4,"nettle_plant":6,"moss_01":12}:raise ValueError("Actual medium and micro-growth trial role counts differ")
    proof={}
    for stage in stages:
        textures=re.findall(r"STUDIO_CC0_TEXTURE stage="+stage+r" path=(\S+) bound=([01]) default=([01]) platform=(\d+)x(\d+) resident=(\d+) available=(\d+) ready=([01])",data)
        totals=re.findall(r"STUDIO_CC0_TEXTURES stage="+stage+r" materials=(\d+) source=(\d+) ready=(\d+) full_2k=([01])",data)
        seats=re.findall(r"STUDIO_CC0_TRIAL_SEAT stage="+stage+r" node=(\S+) repeat=(\d+) physical=([01]) heel_error_cm=(-?[.\d]+) rooted_cpd=([01]) wpo=([01]) query_collision=([01])",data)
        if len(textures)!=22 or len({r[0] for r in textures})!=22 or len(totals)!=1 or len(seats)!=40 or {(r[0],r[1]) for r in seats}!=candidates:
            raise ValueError("Actual source texture/seat readback incomplete: "+stage)
        if "Settled" in stage and (totals[0]!=("6","22","22","1") or any(r[1:5]!=("1","0","2048","2048") or int(r[5])<=0 or r[5]!=r[6] or r[7]!="1" for r in textures)):
            raise ValueError("Actual settled 2K material texture residency not proven")
        cpd=re.findall(r"STUDIO_CC0_TRIAL_CPD stage="+stage+r" node=(\S+) repeat=(\d+) live=([01]) has=([01]) actual=(\S+) expected=(\S+) catalog_z=(\S+) live_z=(\S+) root=([01])",data)
        if len(cpd)!=40 or {(r[0],r[1]) for r in cpd}!=candidates:raise ValueError("Actual exact live geometry CPD values missing")
        cpd_by={(r[0],r[1]):r for r in cpd}
        by={(r[0],r[1]):r for r in seats}
        for role,node,repeat,*_ in rows:
            seat=by[(node,repeat)]
            living=int(role not in ("dead_tree_trunk_02","root_cluster_01"))
            cp=cpd_by[(node,repeat)]
            actual=tuple(map(float,cp[4].split(",")));expected=tuple(map(float,cp[5].split(",")))
            if cp[2]!="1" or len(actual)!=4 or len(expected)!=4 or any(not math.isfinite(v) for v in (*actual,*expected,float(cp[6]),float(cp[7]))) or abs(float(cp[6])-float(cp[7]))>.05 or int(cp[8])!=living:
                raise ValueError("Actual source/geometry CPD witness differs")
            if living and (cp[3]!="1" or actual!=expected):
                raise ValueError("Actual rooted CPD does not equal assigned live geometry floats")
            if seat[2]!="1" or not 0<=float(seat[3])<=.8 or int(seat[4])!=living or int(seat[5])!=living or seat[6]!="0":
                raise ValueError("Actual private CC0 rooted seat movement/collider state differs")
        proof[stage]={"actual_textures":textures,"actual_seats":seats,"actual_cpd":cpd,"summary":totals[0]}
    return {"roles":role_counts,"native_lod0_sources":28,"actual_placements_per_visit":40,"actual_stages":proof,"full_world_conversion":False,"optical_motion_claim":False,"collision_admission":False,"visual_review_required":True}
