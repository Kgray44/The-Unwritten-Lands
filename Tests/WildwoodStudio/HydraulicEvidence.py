"""Strict actual Studio water-section, terrain/contact and camera receipt.

No screenshot pixel aesthetic is inferred here. Existing independent complete
coverage route must also pass; human comparison of actual Bank/shore remains.
"""
import hashlib, math, re, struct
from pathlib import Path

REGIONS=("Forest","Bank","Raised","Slope","Offtrail","ForestReturn")
BASELINE={"source":"59c1547c26f4cb634fa9a46a39580b69b9119dee","terrain_digest":"19500586",
          "bank_xy_m":[32.,24.],"arrival_xy_m":[-36.,-92.],
          "bank_wide_sha256":"8afa225233cdfc1791c953cef413833656c979c8727f8d120895a826169c6909",
          "native_log_sha256":"fead3555a59cc67f3a91bb4a022cde3a7c732cde2b8ff48044aa5bb4f2e92765"}

def require(ok,why):
    if not ok: raise ValueError(why)

def rows(data,prefix):
    out=[]
    for line in data.splitlines():
        marker=prefix+" "
        if marker not in line: continue
        tail=line.split(marker,1)[1]
        items=re.findall(r"([a-zA-Z_0-9]+)=([^\s]+)",tail);kv=dict(items)
        require(bool(kv) and len(kv)==len(items),"malformed or duplicate keys "+prefix)
        out.append(kv)
    return out

def one(data,prefix):
    v=rows(data,prefix);require(len(v)==1,"expected exactly one "+prefix);return v[0]

def num(row,key):
    try: v=float(row[key])
    except (ValueError,KeyError): raise ValueError("missing numeric "+key)
    require(math.isfinite(v),"non-finite "+key);return v

def integer(row,key):
    v=num(row,key);require(v==int(v),"not integer "+key);return int(v)

def xy(row,key):
    try: v=tuple(float(x) for x in row[key].split(","))
    except (KeyError,ValueError): raise ValueError("missing coordinate "+key)
    require(len(v)==2 and all(math.isfinite(x) for x in v),"invalid coordinate "+key);return v

def image(path):
    b=path.read_bytes()
    require(len(b)>8192 and b[:8]==b"\x89PNG\r\n\x1a\n" and b[12:16]==b"IHDR","actual screenshot absent or invalid")
    require(struct.unpack(">II",b[16:24])==(1280,720),"wrong actual screenshot dimensions")
    return {"path":str(path),"sha256":hashlib.sha256(b).hexdigest(),"bytes":len(b)}

def inspect(data,profile):
    require(data.count("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6")==1,
            "existing six actual geographic corridors are required")
    require("STUDIO_HYDRAULIC_WITNESS FAIL" not in data and "STUDIO_COVERAGE FAIL" not in data,"native hydraulic/coverage failure")
    world=one(data,"STUDIO_WORLD ready=1")
    stage=one(data,"STUDIO_HYDRAULIC_STAGE")
    ponds=one(data,"STUDIO_HYDRAULIC_PONDS")
    mesh=one(data,"STUDIO_HYDRAULIC_MESH")
    section=one(data,"STUDIO_HYDRAULIC_SECTION")
    digest=stage.get("new_terrain_digest")
    require(re.fullmatch(r"[0-9a-f]{8}",digest or "") and digest==world.get("digest") and digest!=BASELINE["terrain_digest"],"new full native terrain digest not observed")
    require(integer(stage,"revision")==1 and integer(stage,"design_channel_nodes")>=300 and integer(stage,"bankfull_lowered")>0 and num(stage,"max_drop_m")>0,"actual bankfull stage missing")
    require(integer(ponds,"basins")>0 and integer(ponds,"lowered_nodes")>0 and num(ponds,"max_drop_m")>0 and integer(ponds,"connected_spill")==1,"actual connected pond spill missing")
    require(integer(mesh,"vertices")==integer(section,"vertices")>0 and integer(mesh,"faces")==integer(section,"faces")==integer(world,"water_triangles")>0,"native section topology mismatch")
    for key in ("wet_area_m2","steep_area_m2","max_grade"):
        require(num(mesh,key)>=0 and num(section,key)>=0 and abs(num(mesh,key)-num(section,key))<=.02,"actual water section "+key+" differs")
    require(integer(mesh,"inland_uv")==1 and integer(mesh,"flow_solved")==0 and mesh.get("material","").startswith("/Game/"),"water material or unsolved flow scope invalid")
    require(integer(section,"actual_section")==1 and integer(section,"material_abi")==1 and 0<=num(section,"max_water_error_cm")<=1.5,"actual water vertices/material readback missing")
    region_rows=rows(data,"STUDIO_HYDRAULIC_REGION")
    regions={r.get("scene"):r for r in region_rows}
    require(len(region_rows)==9 and set(regions)==set(REGIONS)|{"BankReference","ArrivalReference","Shore"},"signed actual hydraulic regions incomplete")
    for name,row in regions.items():
        require(integer(row,"actual_section")==1 and integer(row,"material_abi")==1 and integer(row,"dry")==1 and 0<=num(row,"depth_m")<=.025,"actual safe dry anchor "+name)
        faces,probes,wet,shallow=(integer(row,k) for k in ("faces","probes","wet_contacts","shallow"))
        require(faces>=0 and probes==min(32,faces) and wet+shallow==probes and wet>=0 and shallow>=0,"actual contact count "+name)
        require(all(0<=num(row,k)<=num(row,"area_m2")+.00001 for k in ("steep_area_m2","wet_steep_m2","cross_steep_m2")) and num(row,"max_grade")>=0,"invalid actual region surface metrics "+name)
        require(all(0<=num(row,k)<=1.5 for k in ("max_water_error_cm","max_ground_error_cm","max_contact_error_cm")),"actual water/contact agreement "+name)
        if name in ("Bank","BankReference","Shore"):require(faces>=10 and wet>=4,"actual wet physical samples absent "+name)
    bank=regions["BankReference"];arrival=regions["ArrivalReference"]
    require(xy(bank,"xy_m")==tuple(BASELINE["bank_xy_m"]) and xy(arrival,"xy_m")==tuple(BASELINE["arrival_xy_m"]),"actual historical dry anchors absent")
    require(num(bank,"wet_steep_m2")<=.01 and num(bank,"cross_steep_m2")<=.10 and num(bank,"max_grade")<=1.0,"false steep Bank water surface remains")
    views_list=rows(data,"STUDIO_HYDRAULIC_VIEW");views={v.get("scene"):v for v in views_list}
    require(len(views_list)==7 and set(views)==set(REGIONS)|{"Shore"},"actual camera witnesses incomplete")
    for name,v in views.items():
        require(math.dist(xy(v,"requested_xy_m"),xy(v,"actual_xy_m"))<=3.25 and 45<=num(v,"fov")<=130,"actual camera anchor "+name)
        try: camera=tuple(float(x) for x in v["camera_world_cm"].split(","))
        except (KeyError,ValueError): raise ValueError("actual camera position absent "+name)
        require(len(camera)==3 and all(math.isfinite(x) for x in camera) and abs(num(v,"pitch"))<=90 and math.isfinite(num(v,"yaw")),"actual camera pose "+name)
        require(xy(v,"requested_xy_m")==xy(regions[name],"xy_m"),"camera/physical witness anchor mismatch "+name)
    require(integer(views["Bank"],"matched_bank_position")==1 and math.dist(xy(views["Bank"],"actual_xy_m"),tuple(BASELINE["bank_xy_m"]))<=.1,"historical Bank still dry but actual matched camera/player position missing")
    sw=one(data,"STUDIO_HYDRAULIC_SHORE_WET")
    require(integer(sw,"actual_contact")==1 and num(sw,"depth_m")>.10 and num(sw,"surface_m")<.05 and 0<=num(sw,"error_cm")<=1.5,"actual shore sea-level contact absent")
    require(math.dist(xy(sw,"xy_m"),xy(regions["Shore"],"xy_m"))<=8.01 and max(abs(x) for x in xy(regions["Shore"],"xy_m"))>=200.,"shore witness not at actual outer geography")
    corridor=one(data,"STUDIO_HYDRAULIC_SHORE_CORRIDOR");walk=one(data,"STUDIO_HYDRAULIC_SHORE_PASS")
    require(num(corridor,"required_cm")>100 and integer(corridor,"physical_samples")>=math.ceil(num(corridor,"required_cm")/25.) and num(walk,"actual_walk_cm")>=100 and integer(walk,"dry")==1 and integer(walk,"actual_input")==1,"actual full dry shore walking corridor failed")
    folder=Path(profile)/"Saved"/"Screenshots"
    images={n:image(folder/(n+".png")) for n in ("StudioCoverageBankWide","StudioCoverageSlopeWide","StudioHydraulicShoreWide","StudioHydraulicShoreWalked")}
    require(len({v["sha256"] for v in images.values()})==len(images),"duplicate actual water comparison screenshot")
    return {"status":"ACTUAL_HYDRAULIC_GEOMETRY_CONTACT_PASS_PENDING_VISUAL_REVIEW",
            "old_reference":BASELINE,"new_full_native_terrain_digest":digest,"stage":stage,"ponds":ponds,"source_mesh":mesh,
            "actual_native_section":section,"regions":regions,"views":views,"shore_contact":sw,"shore_corridor":corridor,"shore_walk":walk,
            "images":images,"renderer_visual_review_required":True,"matched_position_not_claimed_identical_camera":True,
            "flow_solved":False,"actual_player_water_crossing_claim":False,"release_eligible":False}
