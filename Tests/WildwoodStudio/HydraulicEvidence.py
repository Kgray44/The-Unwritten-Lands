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

def inspect(data,profile,close=False,rock_shelf=False):
    require(data.count("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6")==1,
            "existing six actual geographic corridors are required")
    require("STUDIO_HYDRAULIC_WITNESS FAIL" not in data and "STUDIO_COVERAGE FAIL" not in data,"native hydraulic/coverage failure")
    world=one(data,"STUDIO_WORLD ready=1")
    stage=one(data,"STUDIO_HYDRAULIC_STAGE")
    ponds=one(data,"STUDIO_HYDRAULIC_PONDS")
    mesh=one(data,"STUDIO_HYDRAULIC_MESH")
    section=one(data,"STUDIO_HYDRAULIC_SECTION")
    rapid=one(data,"STUDIO_HYDRAULIC_RAPIDS")
    digest=stage.get("new_terrain_digest")
    require(re.fullmatch(r"[0-9a-f]{8}",digest or "") and digest==world.get("digest") and digest!=BASELINE["terrain_digest"],"new full native terrain digest not observed")
    require(integer(stage,"revision")==1 and integer(stage,"design_channel_nodes")>=300 and integer(stage,"bankfull_lowered")>0 and num(stage,"max_drop_m")>0,"actual bankfull stage missing")
    require(integer(ponds,"basins")>0 and integer(ponds,"lowered_nodes")>0 and num(ponds,"max_drop_m")>0 and integer(ponds,"connected_spill")==1,"actual connected pond spill missing")
    # Distinct opt-in dry physical revision ONLY. Normal callers retain the
    # exact current terrain digest, with every hydraulic predicate unchanged.
    if rock_shelf:
        shelf=one(data,"STUDIO_ROCK_SHELF_REVISION")
        require(integer(shelf,"revision")==2 and shelf.get("geometry_digest")==digest=="98e99820" and integer(shelf,"physical_geometry")==integer(shelf,"distinct_revision")==1,"actual distinct dry physical terrain revision missing")
    else:
        require(not rows(data,"STUDIO_ROCK_SHELF_REVISION"),"unexpected experimental physical terrain")
    require(digest==("98e99820" if rock_shelf else "eb983d61") and integer(mesh,"source_unique_vertices")==51548 and
            integer(mesh,"vertices")==integer(section,"vertices")>=integer(mesh,"source_unique_vertices") and
            integer(mesh,"faces")==integer(section,"faces")==integer(world,"water_triangles")==87131,
            "exact native hydraulic source/section topology mismatch")
    require(integer(section,"sections")==3 and integer(section,"source_indices")==1,"registered exact role sections missing")
    require(integer(rapid,"ordinary_faces")==83450 and integer(rapid,"rapid_faces")==3623 and integer(rapid,"shallow_edge_faces")==58 and
            integer(rapid,"unsupported_faces")==0 and num(rapid,"unsupported_steep_m2")==0 and integer(rapid,"flow_solved")==0,
            "actual geometric rapid ownership or unsupported steep faces differ")
    require(0<num(rapid,"actual_width_m")<=9.8 and 0<num(rapid,"design_width_m")<=9.8 and 0<=num(rapid,"edge_overshoot_m")<=1.415 and
            0<=num(rapid,"max_cross")<=1. and 1.<num(rapid,"max_grade")<=2. and 0<num(rapid,"shallow_area_m2")<1.,
            "actual narrow rapid geometry/cross/edge proof missing")
    expected_roles=("ordinary","rapid","shallow_edge")
    submitted=rows(data,"STUDIO_HYDRAULIC_ROLE")
    native_roles=rows(data,"STUDIO_HYDRAULIC_ACTUAL_ROLE")
    require(len(submitted)==len(native_roles)==3,"three independent native water roles required")
    for i,(a,b) in enumerate(zip(submitted,native_roles)):
        require(integer(a,"section")==integer(b,"section")==i and a.get("role")==b.get("role")==expected_roles[i] and
                integer(a,"vertices")==integer(b,"vertices")>0 and integer(a,"faces")==integer(b,"faces")==integer(rapid,expected_roles[i]+"_faces"),
                "native role topology or ownership mismatch")
        require(integer(a,"source_indices")==1 and integer(a,"collision")==0 and integer(b,"exact_source")==1 and
                integer(b,"material_abi")==1 and integer(a,"actual_section")==integer(b,"actual_section")==1 and
                integer(a,"flow_solved")==integer(b,"flow_solved")==0 and num(b,"area_m2")>0,
                "native role source, material, collision or flow scope differs")
        require(integer(b,"probes")==min(16,integer(b,"faces")) and integer(b,"wet_contacts")>=0 and integer(b,"shallow")>=0 and
                integer(b,"wet_contacts")+integer(b,"shallow")==integer(b,"probes") and
                (i!=1 or integer(b,"wet_contacts")>0) and (i!=2 or integer(b,"wet_contacts")==0),
                "independent actual terrain collision/public contact for hydraulic role missing")
    require(sum(integer(x,"vertices") for x in native_roles)==integer(section,"vertices") and
            sum(integer(x,"faces") for x in native_roles)==integer(section,"faces") and
            abs(sum(num(x,"area_m2") for x in native_roles)-num(section,"wet_area_m2"))<=.001 and
            abs(num(native_roles[1],"area_m2")-num(rapid,"rapid_area_m2"))<=.001 and
            abs(num(native_roles[2],"area_m2")-num(rapid,"shallow_area_m2"))<=.001,
            "native role aggregate geometry mismatch")
    for key in ("wet_area_m2","steep_area_m2","max_grade"):
        require(num(mesh,key)>=0 and num(section,key)>=0 and abs(num(mesh,key)-num(section,key))<=.02,"actual water section "+key+" differs")
    require(integer(mesh,"inland_uv")==1 and integer(mesh,"flow_solved")==0 and mesh.get("material","").startswith("/Game/"),"water material or unsolved flow scope invalid")
    require(integer(section,"actual_section")==1 and integer(section,"material_abi")==1 and 0<=num(section,"max_water_error_cm")<=1.5,"actual water vertices/material readback missing")
    region_rows=rows(data,"STUDIO_HYDRAULIC_REGION")
    regions={r.get("scene"):r for r in region_rows}
    require(len(region_rows)==9+int(close) and set(regions)==set(REGIONS)|{"BankReference","ArrivalReference","Shore"}|({"PondOutlet"} if close else set()),"signed actual hydraulic regions incomplete")
    for name,row in regions.items():
        require(integer(row,"actual_section")==1 and integer(row,"material_abi")==1 and integer(row,"dry")==1 and 0<=num(row,"depth_m")<=.025,"actual safe dry anchor "+name)
        faces,probes,wet,shallow=(integer(row,k) for k in ("faces","probes","wet_contacts","shallow"))
        require(faces>=0 and probes==min(32,faces) and wet+shallow==probes and wet>=0 and shallow>=0,"actual contact count "+name)
        require(all(0<=num(row,k)<=num(row,"area_m2")+.00001 for k in ("steep_area_m2","wet_steep_m2","cross_steep_m2")) and num(row,"max_grade")>=0,"invalid actual region surface metrics "+name)
        require(all(0<=num(row,k)<=1.5 for k in ("max_water_error_cm","max_ground_error_cm","max_contact_error_cm")),"actual water/contact agreement "+name)
        if name in ("Bank","BankReference","Shore","PondOutlet"):require(faces>=10 and wet>=4,"actual wet physical samples absent "+name)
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
    close_receipt=inspect_close(data,folder) if close else None
    return {"status":"ACTUAL_HYDRAULIC_GEOMETRY_CONTACT_PASS_PENDING_VISUAL_REVIEW",
            "old_reference":BASELINE,"new_full_native_terrain_digest":digest,"stage":stage,"ponds":ponds,"source_mesh":mesh,
            "actual_native_section":section,"actual_native_roles":native_roles,"rapid_geometry":rapid,"regions":regions,"views":views,"shore_contact":sw,"shore_corridor":corridor,"shore_walk":walk,
            "images":images,"ground_scale_outlet_close":close_receipt,"renderer_visual_review_required":True,"matched_position_not_claimed_identical_camera":True,
            "flow_solved":False,"actual_player_water_crossing_claim":False,"release_eligible":False}


def inspect_close(data,folder):
    outlet=one(data,"STUDIO_HYDRAULIC_OUTLET")
    require(integer(outlet,"connected_spill")==1 and integer(outlet,"flow_solved")==0 and num(outlet,"actual_depth_m")>=.10 and num(outlet,"contact_error_cm")<=1.5,"actual connected outlet contact absent")
    depth=rows(data,"STUDIO_HYDRAULIC_DEPTH_PROFILE")
    require(len(depth)==9 and [integer(x,"index") for x in depth]==list(range(9)),"exact outlet dry-to-wet terrain transect absent")
    require(integer(depth[0],"wet")==0 and integer(depth[-1],"wet")==1 and num(depth[-1],"depth_m")>=.10,"outlet dry/wet physical endpoints absent")
    for row in depth:
        require(abs(num(row,"depth_m")-max(0.,num(row,"stage_m")-num(row,"terrain_m")))<.00001,"outlet exact depth mismatch")
    low_rows=rows(data,"STUDIO_HYDRAULIC_LOW");low={x.get("scene"):x for x in low_rows}
    require(len(low_rows)==3 and set(low)=={"Bank","PondOutletBefore","PondOutlet"},"actual low Bank/outlet camera evidence absent")
    for name,row in low.items():
        require(integer(row,"crouched")==1 and integer(row,"grounded")==1 and abs(num(row,"pitch"))<=90,"actual low crouched dry geometry "+name)
        if name!="PondOutletBefore":require(num(row,"actual_cm")>=25,"actual low lateral motion absent "+name)
    corridor=one(data,"STUDIO_HYDRAULIC_OUTLET_CORRIDOR")
    require(integer(corridor,"dry_capsule")==1 and integer(corridor,"physical_samples")>=math.ceil(num(corridor,"required_cm")/25.),"actual low outlet dry capsule corridor absent")
    contacts={}
    for scene in ("Bank","PondOutlet"):
        begins=[x for x in rows(data,"STUDIO_HYDRAULIC_CONTACT_BEGIN") if x.get("scene")==scene]
        ends=[x for x in rows(data,"STUDIO_HYDRAULIC_CONTACT_END") if x.get("scene")==scene]
        require(len(begins)==1 and len(ends)==1 and integer(begins[0],"actual_opportunity")==1 and integer(ends[0],"settled")==1,"actual ground contact scope absent "+scene)
        a=data.index("STUDIO_HYDRAULIC_CONTACT_BEGIN scene="+scene);b=data.index("STUDIO_HYDRAULIC_CONTACT_END scene="+scene)
        require(b>a,"ground contact markers reordered")
        scope=data[a:b]
        soles=re.findall(r"STUDIO_LIFE_SOLE serial=(\d+) side=[01] physical=1 speed=([.\d]+) landing=([.\d]+) wet=([.\d]+) rain=([.\d]+) groups=(\d+) moved=(\d+) snaps=(\d+) snap_sound=([01]) dust=(\d+) active=(\d+)",scope)
        moved=re.findall(r"GROUND_WITNESS_MOVE index=(\d+) code=(\d+) mesh=(\S+) speed=([.\d]+) landing=([.\d]+) wet=([.\d]+) rain=([.\d]+) distance=([.\d]+) lift=([.\d]+) broken=([01]) pieces=(\d+) active=(\d+) resting=(\d+) rooted=([01])",scope)
        recover=re.findall(r"GROUND_WITNESS_ROOT_RECOVER index=\d+ heel_error_cm=([.\d]+) peak_bend_rad=([.\d]+) end_bend_rad=([.\d]+)",scope)
        settle=re.findall(r"STUDIO_LIFE_SETTLE index=\d+ rooted=([01]) broken=([01]) actual_delta_or_gap_cm=([.\d]+)",scope)
        restores=re.findall(r"STUDIO_LIFE_RESTORE index=\d+ settled=[01] actual=([01]) rooted=[01]",scope)
        names={404:"BirchTorn",405:"NeedleCast",407:"ForkedTwig",408:"StormStick",409:"BarkScroll"}
        leaf=twig=dry_leaf=dry_twig=rooted=snap=0;valid=True
        for m in moved:
            index,code,mesh,speed,landing,wet,rain,distance,lift,broken,pieces,active,resting,root=m
            c=int(code)
            if root=="1":
                rooted+=1;continue
            valid&=c in names and mesh==f"/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_{names.get(c,'')}.SM_Litter_{names.get(c,'')}"
            if c in (404,405) and float(distance)>0:
                leaf+=1;dry_leaf+=int(max(float(wet),float(rain))<.22)
            if c in (407,408) and float(distance)>0:
                twig+=1;dry_twig+=int(max(float(wet),float(rain))<.22)
            if broken=="1":
                snap+=1;valid&=c in (407,408) and int(pieces)==2 and max(float(wet),float(rain))<.22 and (float(speed)+.35*float(landing))/650.>.44
        displaced=sum(1 for r,br,v in settle if r=="0" and br=="0" and float(v)>.02)
        fractured=sum(1 for r,br,v in settle if r=="0" and br=="1" and float(v)>1.)
        valid&=all(float(e)<=.02 and float(p)>0 and float(f)<=.001 for e,p,f in recover)
        valid&=all(x=="1" for x in restores) and (not snap or fractured>0)
        actual_snap=sum(int(x[7]) for x in soles);dust=sum(int(x[9]) for x in soles)
        valid&=actual_snap==snap and all(0<=int(x[7])<=int(x[6])<=2 and int(x[6])<=int(x[10]) and (not int(x[6]) or int(x[5])>0) and (not int(x[7]) or max(float(x[3]),float(x[4]))<.22) and int(x[8])<=int(x[7]) and int(x[9])<=5 and int(x[10])<=8 for x in soles)
        qualified=bool(valid and soles and dry_leaf and dry_twig and rooted and recover and restores and displaced)
        contacts[scene]={"status":"MEASURED_ACTUAL_LEAF_TWIG_ROOT_CONTACT" if qualified else "NOT_QUALIFIED_ACTUAL_CONDITIONS_OR_CONTACT",
                         "opportunity":begins[0],"actual_sole_events":len(soles),"leaf_moves":leaf,"twig_moves":twig,"dry_leaf_moves":dry_leaf,"dry_twig_moves":dry_twig,"rooted_moves":rooted,
                         "stationary_root_recoveries":len(recover),"loose_displacements":displaced,"actual_snaps":snap,"dust_emitted":dust,
                         "input_forced":False,"visual_review_required":True}
    images={n:image(folder/(n+".png")) for n in ("StudioCoverageBankGround","StudioCoverageBankGroundShifted","StudioHydraulicPondOutletLow","StudioHydraulicPondOutletShifted")}
    require(len({v["sha256"] for v in images.values()})==len(images),"duplicate actual low Bank/outlet screenshot")
    return {"outlet":outlet,"depth_profile":depth,"low_cameras":low,"dry_corridor":corridor,"ground_contact":contacts,"images":images,
            "physical_depth_profile_not_wireframe_claim":True,"actual_player_water_crossing_claim":False,"visual_review_required":True}
