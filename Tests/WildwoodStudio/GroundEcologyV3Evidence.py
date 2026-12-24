"""Strict isolated V1/V3 and actual BaseColor role visualization receipts."""
import hashlib,math,re,struct
from pathlib import Path
SCENES=("Forest","Bank","Raised")
SHOTS=("Wide","Ground","GroundShifted")
ARMS={"V1":("private_height_blend_trial","MI_WildwoodStudioGround",False),
      "V3":("private_ecology_v3_trial","MI_WildwoodStudioGroundEcologyV3",False),
      "WeightsA":("private_ecology_v3_weight_A","MI_WildwoodStudioGroundEcologyV3WeightsA",True),
      "WeightsB":("private_ecology_v3_weight_B","MI_WildwoodStudioGroundEcologyV3WeightsB",True)}
def req(ok,msg):
    if not ok:raise ValueError(msg)
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def one(data,pattern):
    r=re.findall(pattern,data);req(len(r)==1,"Missing unique native evidence: "+pattern);return r[0]
def vec(v):
    a=tuple(map(float,v.split(",")));req(len(a)==3 and all(math.isfinite(x) for x in a),"Invalid actual vector");return a
def close(a,b,t):return len(a)==len(b) and all(abs(x-y)<=t for x,y in zip(a,b))
def aim(rotation):
    p,y,_=map(math.radians,rotation);return (math.cos(p)*math.cos(y),math.cos(p)*math.sin(y),math.sin(p))
def direction_close(a,b):return sum(x*y for x,y in zip(a,b))>.99995
def texture_sources(mode):
    def obj(p):return p+"."+p.rsplit("/",1)[-1]
    root="/Game/Foundry/";mapping={}
    for layer,relative,names in (("Soil","Scans/Floor/wjvpaff_tier_1/Textures/",("T_wjvpaff_4K_B","T_wjvpaff_4K_N","T_WildwoodLantern_ORH")),("Rock","Scans/Cliff/xibjbg3_tier_1/Textures/",("T_xibjbg3_4K_B","T_xibjbg3_4K_N","T_WildwoodLantern_CliffORH"))):
        for k,n in zip(("Base","Normal","ORH"),names):mapping[layer+k]=(obj(root+relative+n),4096)
    for layer,source in (("Moss" if mode=="V1" else "MossLitter","Moss"),("Leaf","Leaf"),("Needle","Needle")):
        for k in ("Base","Normal","ORH"):mapping[layer+k]=(obj(root+"OrganicStudy/T_Lh"+source+k),2048)
    if mode!="V1":
        for k in ("Base","Normal","ORH"):mapping["GreenMoss"+k]=(obj(root+"StudioTerrain/EcologyV2/T_Moss001"+k),2048)
    return mapping
def textures(data,scene,mode):
    stage="Coverage"+scene;expected=texture_sources(mode)
    rows=re.findall(r"STUDIO_GROUND_TEXTURE scene="+stage+r" parameter=(\S+) (.+)",data)
    req(len(rows)==len(expected) and {x[0] for x in rows}==set(expected),"Exact actual source bindings "+scene)
    out={}
    for key,value in rows:
        path,size=expected[key]
        s=re.fullmatch(r"bound=1 source=(\d+)x(\d+) expected=(\d+) source_exact=1 default=0 resource=1 virtual=0 platform=(\d+)x(\d+) available_mips=(\d+) resident_mips=(\d+) resident_extent_estimate=(\d+)x(\d+) asset=(\S+)",value.strip())
        req(s is not None,"Actual texture resource not ready: "+key);n=list(map(int,s.groups()[:-1]))
        req(n[:5]==[size]*5 and n[5]==n[6] and n[5]>0 and n[7:]==[size,size] and s[10]==path,"Wrong source/path/full residency: "+key)
        out[key]=value
    count=len(expected)
    req(one(data,r"STUDIO_GROUND_TEXTURES scene="+stage+r" trial=1 bindings=(\d+) source_exact=(\d+) non_default=(\d+) resident=(\d+) unexpected_virtual=0 ready=1")==tuple([str(count)]*4),"Actual texture summary mismatch")
    return out
def verify_shot(data,scene,shot,mode,ev):
    row=one(data,r"STUDIO_MATERIAL_SHOT scene="+scene+r" shot="+shot+r" frame=(\d+) visual=(\d) buffer=(\S+) eye=(\S+) rotation=(\S+) fov=(\S+) pawn_local_cm=(\S+)")
    frame=int(row[0]);debug=ARMS[mode][2];eye,rotation,pawn=vec(row[3]),vec(row[4]),vec(row[6]);fov=float(row[5])
    req(row[1]==str(int(debug)) and row[2]==("BaseColor" if debug else "Lit") and math.isfinite(fov) and 1<fov<179,"Actual viewport mode/pose mismatch")
    ready_stage=scene+("WidePostDiagnostic" if shot=="Wide" else shot)
    readiness=re.findall(r"STUDIO_CAPTURE_READY stage="+ready_stage+r" frame=(\d+) shaders=0 assets=0 compiling=0 editor_manager=1 streak=(\d+)",data)
    req(any(0<=frame-int(f)<=2 and int(n)>=8 for f,n in readiness),"Actual shader/asset readiness not associated with shot")
    native=re.findall(r"STUDIO_MATERIAL_RENDER_FAMILY frame=(\d+) visual=(\d) buffer=(\S+) fixed=(\d) ev=(\S+) eye=(\S+) aim=(\S+)",data)
    matched=[]
    for r in native:
        if abs(int(r[0])-frame)>8:continue
        if r[1]!=str(int(debug)) or r[2]!=("BaseColor" if debug else "None") or r[3]!="1" or abs(float(r[4])-ev)>.0001:continue
        if close(vec(r[5]),eye,2.) and direction_close(vec(r[6]),aim(rotation)):matched.append(r)
    req(bool(matched),"Actual renderer BaseColor/fixed EV/matched pose absent: "+scene+shot)
    return {"frame":frame,"eye":eye,"rotation":rotation,"fov":fov,"pawn":pawn,"render_family":matched}
def image(path):
    raw=path.read_bytes();req(len(raw)>8192 and raw[:8]==b"\x89PNG\r\n\x1a\n" and struct.unpack(">II",raw[16:24])==(1280,720),"Actual 1280x720 PNG missing "+str(path))
    return {"path":str(path),"sha256":sha(path),"bytes":len(raw)}
def parse_arm(data,profile,mode,source,stamp,ev):
    req(mode in ARMS and re.fullmatch(r"[0-9a-f]{40}",source) is not None and math.isfinite(ev), "Invalid exact input")
    req("GENESIS_BUILD Studio "+stamp+" revision="+source[:8] in data and "STUDIO_COVERAGE FAIL" not in data and "Fatal error" not in data,"Actual native identity or failure")
    profile_mode,mi,_=ARMS[mode]
    req(data.count("STUDIO_GROUND mode="+profile_mode+" admitted=1 actual="+mi+" uv_tile_cm=200")==1 and data.count("STUDIO_GROUND_VERTEX_COLOR ecological=1 neutral_reference=0")==1,"Actual intended ground material/vertex data absent")
    out={"world":one(data,r"STUDIO_WORLD ready=1 (.+)"),"scenes":{}}
    for scene in SCENES:
        x={"anchor":one(data,r"STUDIO_COVERAGE_ANCHOR scene="+scene+r" (.+)"),"textures":textures(data,scene,mode),"shots":{}}
        x["weather"]=one(data,r"STUDIO_LIGHT_CLIMATE stage=Coverage"+scene+r" time=([^ ]+) (.+)")[1]
        x["physical_light"]={k:one(data,r"STUDIO_LIGHT_"+k+r" stage=Coverage"+scene+r" frame=\d+ (.+)") for k in ("KEY","SKY","FOG")}
        if mode in ("V1","V3"):x["grade"]=one(data,r"STUDIO_LIGHT_GRADE stage=Coverage"+scene+r" frame=\d+ (.+)")
        req(float(one(data,r"STUDIO_COVERAGE_GROUND_MOVE scene="+scene+r" actual_cm=([.\d]+)"))>=25.,"Actual lateral walk missing")
        neighbor=one(data,r"STUDIO_MATERIAL_NEIGHBOR scene="+scene+r" local_cm=(\S+) diagnostic_reseat=1 crouch=1 grounded=1 half_cm=(\S+) initial_half_cm=(\S+)")
        req(abs(float(neighbor[1])-float(neighbor[2]))<=.2 and float(neighbor[1])>0.,"Actual matched low capsule differs")
        x["neighbor"]=vec(neighbor[0])
        for shot in SHOTS:
            q=verify_shot(data,scene,shot,mode,ev)
            q["image"]=image(profile/"Saved/Screenshots"/("StudioCoverage"+scene+shot+".png"));x["shots"][shot]=q
        req(close(x["shots"]["GroundShifted"]["pawn"],x["neighbor"],2.) and math.dist(x["shots"]["Ground"]["pawn"][:2],x["neighbor"][:2])>80.,"Neighbor is not a distinct matched physical patch")
        out["scenes"][scene]=x
    req(len({q["image"]["sha256"] for s in out["scenes"].values() for q in s["shots"].values()})==9,"Duplicate/nonresponsive actual screenshot")
    return out
def compare(arms):
    req(set(arms)==set(ARMS),"All four independent actual arms required")
    base=arms["V1"]
    for name,a in arms.items():
        req(a["world"]==base["world"],"World identity mismatch "+name)
        for scene in SCENES:
            x,y=base["scenes"][scene],a["scenes"][scene]
            req(x["anchor"]==y["anchor"] and x["weather"]==y["weather"] and x["physical_light"]==y["physical_light"],"Matched habitat/weather/light mismatch "+name+scene)
            if name=="V3":req(x["grade"]==y["grade"],"Lit V1/V3 grade drift")
            req(close(x["neighbor"],y["neighbor"],2.),"Actual matched neighbor mismatch")
            for shot in SHOTS:
                p,q=x["shots"][shot],y["shots"][shot]
                req(close(p["eye"],q["eye"],2.) and close(p["rotation"],q["rotation"],.05) and close(p["pawn"],q["pawn"],2.) and abs(p["fov"]-q["fov"])<=.01,"Actual matched camera/physical seat mismatch "+name+scene+shot)
    for scene in SCENES:
        for shot in SHOTS:
            req(len({a["scenes"][scene]["shots"][shot]["image"]["sha256"] for a in arms.values()})==4,"Arms not actually distinguishable "+scene+shot)
    return {"status":"MATCHED_FIXED_V3_AND_ACTUAL_BASECOLOR_ROLE_VISUALIZATION_PENDING_ART_REVIEW","debug_groups":{"WeightsA":["Soil","MossLitter","Leaf"],"WeightsB":["Needle","Rock","GreenMoss"]},"role_numeric_readback":"No numeric inference from encoded screenshot; actual BaseColor buffer is qualitative role visualization. Raw linear weight extraction separately required.","release_eligible":False,"publication_authority":False}
