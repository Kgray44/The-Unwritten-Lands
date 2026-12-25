"""Strict actual matched high-resolution ground motion protocol.
No optical qualification from native WPO/owner wind/control state alone."""
import hashlib,math,re,struct
from pathlib import Path
from GroundAccentMacroEvidence import EXPECTED,SEATS,ITEMS,SHOTS
TARGETS={n:EXPECTED[n] for n in ("BankCelandine","BankTuft")}
ARMS=("CalmA","BreezeA","CalmB","BreezeB")
def req(ok,msg):
    if not ok:raise ValueError(msg)
def inspect_motion(raw,profile,art):
    req(raw.count("STUDIO_GROUND_MOTION_CAPTURE PASS targets=2 arms=4 samples=3 matched_camera=1 matched_light=1 optical_motion=0 contact_claim=0 release=0")==1 and "STUDIO_GROUND_MACRO_CAPTURE FAIL" not in raw and "LogExit: Exiting." in raw,"Actual matched motion route incomplete")
    req("STUDIO_GROUND_MACRO_FOOT target=" not in raw,"Motion-only followup must not claim contact")
    seats={};items={};tex={};arms={};restores={};shots={};framing={};lights={};fov_options={};fov_restores={};crouch_admissions={}
    for m in re.finditer(SEATS,raw):
        n,id=m.group(1,2);root=tuple(map(float,m.groups()[2:4]));seat=tuple(map(float,m.groups()[4:]))
        req(n in TARGETS and n not in seats and id==TARGETS[n][0] and math.dist(root,TARGETS[n][2])<=.0001 and .9<=math.dist(root,seat)<=1.5,"Exact actual close dry target seat differs")
        seats[n]=seat
    for m in re.finditer(ITEMS,raw):
        n,role,var,id,source,embed,error,rooted,wpo=m.groups()
        req(n in TARGETS and n not in items and (id,int(role))==TARGETS[n][:2] and 0<=float(error)<=1 and rooted==wpo=="1","Exact actual rooted source/contact mismatch")
        items[n]={"source":source,"variant":int(var),"identity":id,"root_seat_error_cm":float(error)}
    for m in re.finditer(r"STUDIO_GROUND_MACRO_TEXTURES target=(\w+) material=(\S+) exact_sources=3 full_2k=3 resident=1",raw):
        req(m[1] in TARGETS and m[1] not in tex,"Exact actual texture witness duplicate");tex[m[1]]=m[2]
    for m in re.finditer(r"STUDIO_GROUND_MOTION_FOV target=(\w+) original=(\d+) requested=65 persistent_write=0",raw):
        req(m[1] in TARGETS and m[1] not in fov_options,"Actual transient walking FOV owner missing or duplicated")
        fov_options[m[1]]=int(m[2])
    for m in re.finditer(r"STUDIO_GROUND_MOTION_FOV_RESTORE target=(\w+) option=(\d+) persistent_write=0",raw):
        req(m[1] in TARGETS and m[1] not in fov_restores,"Actual transient walking FOV restore missing or duplicated")
        fov_restores[m[1]]=int(m[2])
    for m in re.finditer(r"STUDIO_GROUND_MOTION_CROUCH_ADMITTED target=(\w+) attempt=(\d+) actual_fov=([.\d]+) before_wind=1",raw):
        req(m[1] in TARGETS and m[1] not in crouch_admissions and 0<=int(m[2])<5 and abs(float(m[3])-65)<=.0501,"Actual crouched close projection not proven before weather")
        crouch_admissions[m[1]]=int(m[2])
    num=r"([-+.\d]+)"
    for m in re.finditer(r"STUDIO_GROUND_MOTION_ARM target=(\w+) phase=(\w+) requested="+num+","+num+r" actual_base="+num+","+num+r" original="+num+","+num,raw):
        n,phase=m.group(1,2);v=tuple(map(float,m.groups()[2:]));k=(n,phase)
        want=(0.,0.) if phase.startswith("Calm") else (6.,2.)
        req(n in TARGETS and phase in ARMS and k not in arms and v[:2]==v[2:4]==want and all(math.isfinite(x) for x in v),"Exact actual owner weather arm mismatch")
        arms[k]={"actual_base":v[2:4],"original":v[4:6]}
    for m in re.finditer(r"STUDIO_GROUND_MOTION_RESTORE target=(\w+) wind="+num+","+num,raw):
        req(m[1] in TARGETS and m[1] not in restores,"Actual weather restore duplicate")
        restores[m[1]]=tuple(map(float,m.groups()[1:]))
    regex=SHOTS.replace("(Stand|Wind)","(Stand|CalmA|BreezeA|CalmB|BreezeB)")
    for m in re.finditer(regex,raw):
        n,phase,seq,id,role,frame=m.groups()[:6];seq=int(seq);k=(n,phase,seq);v=tuple(map(float,m.groups()[6:-1]));crouch=int(m.groups()[-1]);req(n in TARGETS and (id,int(role))==TARGETS[n][:2] and k not in shots and (phase=="Stand" and seq==0 and not crouch or phase in ARMS and seq in range(3) and crouch),"Actual same-target capture scope differs")
        req(all(math.isfinite(x) for x in v) and abs(v[10]-65)<=.0501,"Actual shot requires ordinary transient 65 degree walking FOV")
        if phase in ARMS:
            want=(0.,0.) if phase.startswith("Calm") else (6.,2.)
            req(math.dist(v[1:3],want)<=.03001 and (abs(v[3])<=.000001 if phase.startswith("Calm") else 0<=v[3]<=1.000001),"Actual owner wind/gust state not separated")
        path=profile/"Saved/Screenshots"/f"StudioGroundMacro{n}{phase}{seq}.png"
        req(path.resolve()==path and path.is_file(),"Actual private screenshot missing")
        data=path.read_bytes();req(data[:8]==b"\x89PNG\r\n\x1a\n" and struct.unpack(">II",data[16:24])==(2560,1600),"Actual exact 2560x1600 image missing")
        shots[k]={"frame":int(frame),"time":v[0],"actual_wind":v[1:3],"gust":v[3],"eye_cm":v[4:7],"rotation":v[7:10],"fov":v[10],"sha256":hashlib.sha256(data).hexdigest(),"path":str(path)}
    fr=r"STUDIO_GROUND_MACRO_FRAMING target=(\w+) phase=(\w+) seq=(\d+) first_person=1 near_nonblocking_corridor=1 root_pixel="+num+","+num+r" upper_pixel="+num+","+num+r" height_cm="+num+r" eye_distance_cm="+num+r" optical_visibility=0"
    for m in re.finditer(fr,raw):
        n,phase,seq=m.group(1,2,3);k=(n,phase,int(seq));v=tuple(map(float,m.groups()[3:]));root=v[:2];upper=v[2:4];h,d=v[4:6]
        req(k in shots and k not in framing and all(math.isfinite(x) for x in v) and 0<h<=60 and 90<=d<=250.001 and math.dist(root,upper)>=(36 if phase=="Stand" else 64) and all(.08*2560<=x<=.92*2560 and .08*1600<=y<=.92*1600 for x,y in (root,upper)),"Actual close target root/upper framing too small/occluded")
        framing[k]={"root_px":root,"upper_px":upper,"height_cm":h,"eye_distance_cm":d}
    for m in re.finditer(r"STUDIO_GROUND_MOTION_LIGHT target=(\w+) phase=(\w+) seq=(\d+) actual=([-+.\d,]+)",raw):
        k=(m[1],m[2],int(m[3]));v=tuple(map(float,m[4].split(",")))
        req(k in shots and k not in lights and len(v)==13 and all(math.isfinite(x) for x in v),"Actual light owner witness invalid")
        lights[k]=v
    req(set(seats)==set(items)==set(tex)==set(restores)==set(TARGETS) and set(framing)==set(shots) and len(shots)==26 and len(lights)==24 and len(arms)==8 and set(crouch_admissions)==set(TARGETS) and fov_options==fov_restores and set(fov_options)==set(TARGETS),"Exact actual matched proof record counts")
    results={}
    tol=(.02,.02,.02,.002,.1,.002,.00001,.1,.0001,.0001,.0001,.001,0.)
    for n in TARGETS:
        keys=[(n,p,i) for p in ARMS for i in range(3)]
        req(raw.index("STUDIO_GROUND_MOTION_CROUCH_ADMITTED target="+n)<raw.index("STUDIO_GROUND_MOTION_ARM target="+n) and raw.index("STUDIO_GROUND_MOTION_RESTORE target="+n)<raw.index("STUDIO_GROUND_MOTION_FOV_RESTORE target="+n),"Actual required pre-crouch and restore order differs")
        req(all(k in lights and k in shots for k in keys),"Missing actual repeated arm frames")
        a=shots[keys[0]];ref=lights[keys[0]];pr=framing[keys[0]]
        req(all(arms[n,p]["original"]==restores[n] for p in ARMS),"Actual original weather restoration differs")
        req(all(shots[x]["frame"]<shots[y]["frame"] and shots[x]["time"]<shots[y]["time"] for x,y in zip(keys,keys[1:])),"Actual ordered arm frames not independently sampled")
        for k in keys:
            x=shots[k];v=lights[k];g=framing[k]
            req(math.dist(x["eye_cm"],a["eye_cm"])<=.251 and math.dist(x["rotation"],a["rotation"])<=.026 and abs(x["fov"]-a["fov"])<=.0101 and math.dist(g["root_px"],pr["root_px"])<=.4 and math.dist(g["upper_px"],pr["upper_px"])<=.4,"Actual fixed camera/projection changed")
            req(all(abs(i-j)<=((t*max(1,abs(j))) if z in (3,5) else t)+1e-7 for z,(i,j,t) in enumerate(zip(v,ref,tol))),"Actual sun/sky/fog/rain/lens changed")
        # Wind vector is the deterministic physically different owner input.
        # Gusts are real and unforced; lack of a meaningful gust is a held arm.
        gusts={p:[shots[n,p,i]["gust"] for i in range(3)] for p in ARMS}
        results[n]={"native_source":items[n],"seat_m":seats[n],"material":tex[n],"actual_gusts":gusts,"breeze_gust_coverage":all(max(gusts[p])>=.2 for p in ("BreezeA","BreezeB")),"frames":[{"phase":k[1],"seq":k[2],**shots[k],"geometry":framing[k],"actual_light":lights[k]} for k in keys],"restored_base_wind":restores[n],"restored_local_fov_option":fov_restores[n],"actual_crouch_admitted_seat_attempt":crouch_admissions[n],"rendered_root_fixed":"PENDING_MANUAL_PIXEL_REVIEW","rendered_differential_motion":"NOT_MEASURED"}
    req(art["actual_ground_art_positions"]["unique_positions"]>0,"Actual strict registered art identity proof absent")
    return {"status":"ACTUAL_MATCHED_MOTION_RASTER_PENDING_OPTICAL_REVIEW","results":results,"actual_raster_count":26,"optical_motion_qualified":False,"contact_claim":False,"release_eligible":False}
