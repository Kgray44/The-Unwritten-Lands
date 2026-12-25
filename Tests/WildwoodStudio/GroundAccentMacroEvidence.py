"""Actual normal-game targeted macro evidence. No optical motion claim."""
import hashlib,math,re,struct
from pathlib import Path
EXPECTED={"BankCelandine":("eb21d94886ba946f",22,(72.98624,65.36767)),"BankTuft":("665a67b552c794ad",21,(72.92308,65.64318)),"ForestBranch":("f8b93dd8ec9107a1",20,(-71.25290,-117.89771))}
SHOTS=r"STUDIO_GROUND_MACRO_SHOT target=(\w+) phase=(Stand|Wind) seq=(\d+) id=([0-9a-f]{16}) role=(\d+) frame=(\d+) time=([.\d]+) wind_mps=([-+.\d]+),([-+.\d]+) gust=([-+.\d]+) eye_cm=([-+.\d]+),([-+.\d]+),([-+.\d]+) rotation=([-+.\d]+),([-+.\d]+),([-+.\d]+) fov=([.\d]+) root_pixel=([-+.\d]+),([-+.\d]+) grounded=1 crouch=([01]) optical_motion=0"
SEATS=r"STUDIO_GROUND_MACRO_SEAT target=(\w+) id=([0-9a-f]{16}) root_xy_m=([-+.\d]+),([-+.\d]+) seat_xy_m=([-+.\d]+),([-+.\d]+) diagnostic_relocation=1"
ITEMS=r"STUDIO_COVERAGE_ITEM scene=(\w+) role=(\d+) variant=(\d+) id=([0-9a-f]{16}) source=(\S+) heel_cm=[^\r\n]+? floor_cm=[^\r\n]+? burial_cm=([.\d]+) error_cm=([.\d]+) mesh_collision=0 proxy_collision=0 rooted=([01]) wpo=([01]) native=1"
def inspect_macro(raw,profile,art):
    if "STUDIO_GROUND_MACRO_CAPTURE FAIL" in raw or raw.count("STUDIO_GROUND_MACRO_CAPTURE PASS targets=3 ordinary_view=1 optical_motion=0 foot_interaction_requires_readback=1 release=0")!=1:
        raise ValueError("Actual macro route did not complete")
    if "LogExit: Exiting." not in raw:raise ValueError("Native process did not cleanly exit")
    seats={};items={};shots={};textures={};feet={};framing={}
    for m in re.finditer(SEATS,raw):
        scene,identity=m.group(1,2);root=tuple(map(float,m.groups()[2:4]));seat=tuple(map(float,m.groups()[4:]))
        if scene not in EXPECTED or scene in seats or identity!=EXPECTED[scene][0] or math.dist(root,EXPECTED[scene][2])>.0001 or not 1.5<=math.dist(root,seat)<=2.5:
            raise ValueError("Actual macro stable target or physical seat mismatch")
        seats[scene]={"target_xy_m":root,"seat_xy_m":seat}
    for m in re.finditer(ITEMS,raw):
        scene,r,v,identity,source,embed,error,rooted,wpo=m.groups();r=int(r)
        if scene not in EXPECTED or scene in items or (identity,r)!=EXPECTED[scene][:2] or float(error)>1 or int(rooted)!=int(r!=20) or int(wpo)!=int(r!=20):
            raise ValueError("Exact actual selected native source/root/collision mismatch")
        items[scene]={"id":identity,"source":source,"role":r,"variant":int(v),"seat_error_cm":float(error),"burial_cm":float(embed)}
    for m in re.finditer(r"STUDIO_GROUND_MACRO_TEXTURES target=(\w+) material=(\S+) exact_sources=3 full_2k=3 resident=1",raw):
        if m[1] not in EXPECTED or m[1] in textures:raise ValueError("Actual exact target texture receipt missing/duplicate")
        textures[m[1]]=m[2]
    for m in re.finditer(SHOTS,raw):
        scene,phase,seq,identity,role,frame=m.groups()[:6];values=tuple(map(float,m.groups()[6:-1]));crouch=int(m.groups()[-1]);seq=int(seq)
        if scene not in EXPECTED or (identity,int(role))!=EXPECTED[scene][:2] or (phase=="Stand" and (seq!=0 or crouch)) or (phase=="Wind" and (seq not in range(4) or crouch!=1)):
            raise ValueError("Actual target/camera phase mismatch")
        if not all(math.isfinite(x) for x in values):raise ValueError("Nonfinite macro camera/wind evidence")
        key=(scene,phase,seq)
        if key in shots:raise ValueError("Duplicate exact actual screenshot event")
        path=profile/"Saved/Screenshots"/f"StudioGroundMacro{scene}{phase}{seq}.png"
        if not path.is_file() or path.resolve()!=path:raise ValueError("Actual normal raster missing")
        data=path.read_bytes()
        if data[:8]!=b"\x89PNG\r\n\x1a\n":raise ValueError("Invalid private screenshot")
        extent=struct.unpack(">II",data[16:24]);px=values[-2:]
        if min(extent)<720 or not(.08*extent[0]<=px[0]<=.92*extent[0] and .08*extent[1]<=px[1]<=.92*extent[1]):raise ValueError("Actual root projection outside captured viewport")
        shots[key]={"frame":int(frame),"time":values[0],"wind_mps":values[1:3],"gust":values[3],"eye_cm":values[4:7],"rotation":values[7:10],"fov":values[10],"root_pixel":px,"extent":extent,"sha256":hashlib.sha256(data).hexdigest(),"path":str(path)}
    for m in re.finditer(r"STUDIO_GROUND_MACRO_FRAMING target=(\w+) phase=(Stand|Wind) seq=(\d+) first_person=1 near_nonblocking_corridor=1 root_pixel=([-+.\d]+),([-+.\d]+) upper_pixel=([-+.\d]+),([-+.\d]+) height_cm=([.\d]+) eye_distance_cm=([.\d]+) optical_visibility=0",raw):
        key=(m[1],m[2],int(m[3])); values=tuple(map(float,m.groups()[3:]))
        if key not in shots or key in framing or not all(math.isfinite(x) for x in values):raise ValueError("Invalid actual first-person projected geometry")
        root,upper=values[:2],values[2:4];h,d=values[4:];w,extent_h=shots[key]["extent"]
        if not 0<h<=60 or not 100<=d<=330.001 or math.dist(root,upper)<3 or not all(.08*w<=a<=.92*w and .08*extent_h<=b<=.92*extent_h for a,b in (root,upper)):
            raise ValueError("Actual first-person geometry projection too small, distant or clipped")
        framing[key]={"root_pixel":root,"upper_pixel":upper,"native_height_cm":h,"eye_distance_cm":d,"optical_visibility":"NOT_MEASURED"}
        shots[key]["framing"]=framing[key]
    if set(framing)!=set(shots):raise ValueError("Missing actual first-person projected geometry witness")
    for m in re.finditer(r"STUDIO_GROUND_MACRO_FOOT target=(\w+) id=([0-9a-f]{16}) eligible=([01]) (?:static_branch=1|dry_corridor=0|moved_cm=([.\d]+) nearest_pawn_cm=([.\d]+) grounded=1) contact_claim=0",raw):
        scene,identity,eligible=m.group(1,2,3)
        if scene not in EXPECTED or scene in feet or identity!=EXPECTED[scene][0] or (scene=="ForestBranch" and eligible!="0"):raise ValueError("Invalid actual ordinary foot route scope")
        feet[scene]={"eligible":eligible=="1","moved_cm":float(m[4]) if m[4] else None,"nearest_pawn_cm":float(m[5]) if m[5] else None}
    if set(seats)!=set(EXPECTED) or set(items)!=set(EXPECTED) or set(textures)!=set(EXPECTED) or set(feet)!=set(EXPECTED) or len(shots)!=15:raise ValueError("Incomplete exact normal macro witness")
    positions=art["actual_ground_art_positions"];contacts=set(positions["contact_stable_ids"])
    for scene in EXPECTED:
        rows=[shots[(scene,"Wind",i)] for i in range(4)]
        if any(rows[i]["frame"]>=rows[i+1]["frame"] or rows[i]["time"]>=rows[i+1]["time"] for i in range(3)):
            raise ValueError("Actual wind frames not independently ordered")
        baseline=rows[0]
        if any(math.dist(baseline["eye_cm"],v["eye_cm"])>2.001 or math.dist(baseline["rotation"],v["rotation"])>.21 or abs(baseline["fov"]-v["fov"])>.0201 or baseline["extent"]!=v["extent"] for v in rows):
            raise ValueError("Actual fixed camera changed during wind sequence")
        feet[scene]["exact_target_contact_proxy_observed"]=EXPECTED[scene][0] in contacts
    return {"status":"ACTUAL_NORMAL_MACRO_RASTER_PENDING_OPTICAL_REVIEW","target_seats":seats,"native_items":items,"actual_materials":textures,
        "frames":[{"scene":k[0],"phase":k[1],"seq":k[2],**v} for k,v in sorted(shots.items())],"actual_foot":feet,
        "rendered_target_visibility":"PENDING_MANUAL_PIXEL_REVIEW","rendered_differential_motion":"NOT_MEASURED","branch_contact_claim":False,"release_eligible":False}
