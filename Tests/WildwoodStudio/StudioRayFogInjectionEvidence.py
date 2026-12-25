"""Independent strict HW ray-sun fog-injection comparison; no process launch. GPU pass proof is separate."""
import hashlib,json,math,os,re,sys,time,subprocess,argparse,importlib.util
from pathlib import Path
ROOT=Path(r"D:\UnwrittenLands");REPO=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
sys.path.insert(0,str(REPO/"Tools"))
import GroundEcologyV3Evidence as E
from StudioLightingCompare import metrics
ARMS={"RayFogOff":0,"RayFogOn":1}
SOURCE=None;STAMP=None;SCENES=("Forest","Bank");SHOTS=("Wide","Ground")
def read(p):return json.loads(p.read_text(encoding="utf-8-sig"))
def req(ok,msg):E.req(ok,msg)
def profile(arm):
    req(arm in ARMS,"Unsupported ray-fog arm")
    hw=sun=1;mist=ARMS[arm]
    groups=("Resolution","ViewDistance","AntiAliasing","Shadow","GlobalIllumination","Reflection","PostProcess","Texture","Effects","Foliage","Shading","Landscape")
    return ("[/Script/Engine.GameUserSettings]\nVersion=5\nResolutionSizeX=1280\nResolutionSizeY=720\nLastUserConfirmedResolutionSizeX=1280\nLastUserConfirmedResolutionSizeY=720\nFullscreenMode=1\nLastConfirmedFullscreenMode=1\nbUseVSync=False\nbUseDynamicResolution=False\n"
        "[Radiance.Graphics]\n"+f"Hardware={hw}\nLumen={hw}\nSun={sun}\nFog={mist}\nReflections=0\nSamples=1\nShelter=0\nStarting=False\n"
        "[ScalabilityGroups]\n"+"\n".join(f"sg.{g}Quality={100 if g=='Resolution' else 3}" for g in groups)+"\n")
def pin(S,row):
    p=Path(row["path"]);req(p.resolve()==p and p.is_relative_to(ROOT),"Only canonical local D receipt path");S.regular(ROOT,p);req(E.sha(p)==row["sha256"],"Receipt changed "+str(p));return p
def engine_profile(data,arm):
    hw=sun=1;mist=ARMS[arm]
    req(not re.search(r"DXGI_ERROR_DEVICE_(?:HUNG|REMOVED)|D3D12.*887a000[56]|GPU Crashed|Fatal error|Failed to compile Material",data,re.I),"Actual GPU/device/shader failure")
    req("Using Highest Feature Level of D3D12: SM6" in data,"Actual D3D12 SM6 missing")
    d=E.one(data,r"RADIANCE_DEVICE allowed=(\d) requested=(\d) enabled=(\d) sun=(\d) lumen=(\d) lighting=(-?\d+) fog=(-?\d+) safe=(\d)")
    req(d==tuple(map(str,(1,hw,hw,sun,hw,0,mist,0))),"Actual master/mode0/sun requested state mismatch: "+str(d))
    st=E.one(data,r"RADIANCE_STATE phase=startup capable=(\d) saved_hw=(\d) active_hw=(\d) master_cvar=(-?\d+) saved_lumen=(\d) lumen_cvar=(-?\d+) gi=(\d) reflections=(\d) gi_quality=(\d) reflection_quality=(\d) saved_sun=(\d) sun=(\d) sun_lights=(\d+) saved_mist=(\d) mist=(\d) restart=(\d)")
    req(st[:7]==tuple(map(str,(1,hw,hw,hw,hw,hw,hw))) and st[8:11]==("3","3",str(sun)) and st[11]==str(sun) and int(st[12])>=1 and st[-3:]==(str(mist),str(mist),"0"),"Effective HW GI unavailable or fallback: "+str(st))
    tail=data[data.index("RADIANCE_DEVICE"):]
    lights=re.findall(r"RADIANCE_SUN requested=(\d) actual=(\d) samples=(-?\d+) fog=(-?\d+)",tail)
    # Startup field settings are applied before game world travel; require actual
    # source-owned component readback after device initialization as well.
    all_lights=re.findall(r"RADIANCE_SUN requested=(\d) actual=(\d) samples=(-?\d+) fog=(-?\d+)",data)
    req(all_lights and all(x[0:2]==(str(sun),str(sun)) and x[3]==str(mist) for x in (lights or all_lights[-1:])), "Actual direct sunlight mode mismatch")
    if sun:req(all(x[2]=="1" for x in (lights or all_lights[-1:])),"Actual one-sample ray sunlight component not proven")
    for scene in SCENES:
        row=E.one(data,r"STUDIO_COVERAGE_LIGHT scene="+scene+r" rt=(-?\d+) rt_enable=(-?\d+) lumen_hw=(-?\d+) gi_method=(-?\d+) vsm=(-?\d+) volumetric=(-?\d+) adaptation=(-?\d+)")
        req(row[:6]==tuple(map(str,(1,hw,hw,1,1,1))),"Native scene renderer settings differ: "+scene+" "+str(row))
        step=E.one(data,r"STUDIO_LIGHT_STAGE stage=Coverage"+scene+r" frame=\d+ profile=baseline gi_method=(-?[.\d]+) lumen_diffuse=(-?[.\d]+) hardware_lumen=(-?[.\d]+) vsm=(-?[.\d]+) volumetric=(-?[.\d]+) fog=(-?[.\d]+)")
        req(tuple(map(float,step))==(1.,1.,float(hw),1.,1.,1.),"Actual diffuse/fog/shadow readback mismatch")
    return {"device":d,"effective":st,"sun_components":lights or all_lights[-1:]}
def near_rows(data,label,frame):
    # Final native eye is sampled every 24 frames; compare the closest sample
    # before and after requested shot when present, not an unrelated frame.
    rows=[]
    for line in data.splitlines():
        if label+" frame=" not in line:continue
        d=dict(re.findall(r"([a-z_][a-z_0-9]*)=([^ ]+)",line))
        if "frame" in d and abs(int(d["frame"])-frame)<=24:rows.append(d)
    req(rows,"No actual shot-local "+label)
    return rows

def field_map(text):return dict(re.findall(r"([a-z_][a-z_0-9]*)=([^ ]+)",text))
def actual_raw_at(data,q):
    # Pre-exposure corrected actual 64x36 SceneColor distribution. Match
    # originating eye, not merely asynchronous sample observation frame.
    rows=near_rows(data,"STUDIO_TRANSPORT_SCENE",q["frame"])
    valid=[d for d in rows if abs(int(d["observed"])-int(d["frame"]))<=10 and E.close(E.vec(d["eye"]),q["eye"],2.) and E.direction_close(E.vec(d["aim"]),E.aim(q["rotation"]))]
    req(valid and all(math.isfinite(float(d[k])) and float(d[k])>=0 for d in valid for k in ("pre","p10","p50","p90","ground75","centre75")) and all(float(d["pre"])>0 for d in valid),"Actual shot-local raw SceneColor readback missing")
    return valid

def parse_lit(data,profile,ev,arm):
    req("GENESIS_BUILD Studio "+STAMP+" revision="+SOURCE[:8] in data and "STUDIO_COVERAGE FAIL" not in data and "Fatal error" not in data,"Actual native identity/failure")
    req(not any(t in data for t in ("STUDIO_HIGHLIGHT_CONTRAST","STUDIO_CANOPY_GROUND_RESPONSE tile=","STUDIO_LITTER_DRIFT_TILE","STUDIO_SLOPE_POCKETS tile=","STUDIO_GROUND_ART_TRIAL admitted=","STUDIO_GRASS_BOUNDS_STAGE","STUDIO_CANOPY_TRANSECT_SHOT")),"Other diagnostic unexpectedly active")
    prof,mi,_=E.ARMS["V1"]
    req(data.count("STUDIO_GROUND mode="+prof+" admitted=1 actual="+mi+" uv_tile_cm=200")==1 and data.count("STUDIO_GROUND_VERTEX_COLOR ecological=1 neutral_reference=0")==1,"Actual V1 and vertex mode")
    mist=ARMS[arm];lux=8.;phase=.2
    admission=field_map(E.one(data,r"(STUDIO_SHAFT_PHASE admitted=.+)"))
    # E.one returns one captured string. The explicit 1/0, source lux and fixed
    # EV attest real owner before renderer startup; stage below attests after.
    req(admission["admitted"]=="1" and admission["arm"]=="baseline" and float(admission["original"])==.2 and float(admission["actual"])==phase and abs(float(admission["fixed_ev"])-ev)<1e-4,"Actual isolated phase admission mismatch")
    out={"world":E.one(data,r"STUDIO_WORLD ready=1 (.+)"),"shaft_phase_admission":admission,"shaft_aim":field_map(E.one(data,r"STUDIO_DIRECT_SHAFT_AIM (.+)")),"scenes":{}}
    shaft=out["shaft_aim"];solar=tuple(map(float,shaft["sun"].split(",")));target=tuple(map(float,shaft["target"].split(",")))
    req(len(solar)==len(target)==2 and all(math.isfinite(v) for v in solar+target) and abs(target[0]-.5*solar[0])<.001 and abs(target[1]-solar[1])<.001,"Actual shaft aim not owned solar-direction derived")
    for scene in SCENES:
        x={"anchor":E.one(data,r"STUDIO_COVERAGE_ANCHOR scene="+scene+r" (.+)"),"textures":E.textures(data,scene,"V1"),"weather":E.one(data,r"STUDIO_LIGHT_CLIMATE stage=Coverage"+scene+r" time=([^ ]+) (.+)")[1],"light":{k:E.one(data,r"STUDIO_LIGHT_"+k+r" stage=Coverage"+scene+r" frame=\d+ (.+)") for k in ("KEY","SKY","FOG","GRADE")},"shots":{}}
        k=field_map(x["light"]["KEY"]);sky=field_map(x["light"]["SKY"]);fog=field_map(x["light"]["FOG"])
        stage=field_map(E.one(data,r"STUDIO_SHAFT_PHASE_STAGE stage=Coverage"+scene+r" frame=\d+ (.+)"))
        req(float(stage["actual"])==float(stage["expected"])==phase and all(stage[z]=="1" for z in ("rt","rt_enable","hwgi","gi","vsm")) and stage["lighting"]=="0" and stage["ray_sun"]=="1" and stage["fog_inject_rt"]==str(mist) and 0<float(stage["grid"]) and 0<float(stage["slices"]) and abs(float(stage["camera_sun_cos"]))<=1,"Actual phase/HWGI/VSM owner differs")
        req(float(fog["phase"])==phase and float(fog["density"])==.0096 and float(fog["extinction"])==1 and float(fog["distance_cm"])==6000 and float(k["scatter"])==1,"Actual unrelated physical scattering owner changed")
        req(float(k["lux"])==lux and float(k["kelvin"])==4900. and all(k[z]=="1" for z in ("use_temperature","cast_shadow","dynamic","volumetric_shadow")) and shaft["key"]==k["component"],"Actual real atmosphere source/light/shadows mismatch")
        req(float(sky["intensity"])==1. and all(sky[z]=="1" for z in ("realtime_requested","realtime_effective","shadow")) and sky["source"]=="0" and fog["volume"]=="1" and float(fog["extinction"])>0,"Actual captured sky/fog owner mismatch")
        eligibility=field_map(E.one(data,r"STUDIO_RAY_FOG_ELIGIBILITY stage="+ "Coverage"+scene+r" frame=\d+ (.+)"))
        req(all(eligibility[z]=="1" for z in ("support","rt_enable","atmosphere","movable","shadow","dynamic","volumetric_shadow","ray_sun")) and eligibility["injection"]==str(mist),"Actual selected directional component eligibility differs")
        x["ray_fog_eligibility"]=eligibility
        x["phase_stage"]=stage;x["key"]=k
        for shot in (SHOTS+("Shaft",) if scene=="Forest" else SHOTS):
            q=E.verify_shot(data,scene,shot,"V1",ev);frame=q["frame"]
            q["image"]=E.image(profile/"Saved/Screenshots"/("StudioCoverage"+scene+shot+".png"))
            if shot=="Shaft":req(E.close(q["rotation"],(target[0],target[1],0.),.3),"Actual shaft camera not matched to real sun")
            eye=near_rows(data,"STUDIO_TRANSPORT_EYE",frame)
            req(all(d["fixed"]=="1" and abs(float(d["fixed_ev"])-ev)<1e-4 and all(d[k]=="1" for k in ("direct","gi","diffuse","sky","fog")) and abs(float(d["highlight"])-.60)<1e-4 and abs(float(d["shadow"])-.73)<1e-4 and float(d["pre"])>0 for d in eye),"Final actual renderer grade/transport mismatch")
            q["eye_readback"]=eye;q["actual_raw_scene"]=actual_raw_at(data,q);x["shots"][shot]=q
        out["scenes"][scene]=x
    req(len({q["image"]["sha256"] for x in out["scenes"].values() for q in x["shots"].values()})==5,"Duplicate actual scene images")
    return out

def matched(arms):
    req(set(arms)==set(ARMS),"Actual two opposed ray-fog injection arms absent")
    base=arms["RayFogOff"];trial=arms["RayFogOn"];out={}
    req(trial["world"]==base["world"] and trial["shaft_aim"]==base["shaft_aim"],"Actual world or solar-derived view differs")
    for scene in SCENES:
        x,y=base["scenes"][scene],trial["scenes"][scene]
        req(all(x[k]==y[k] for k in ("anchor","weather","textures")),"Matched physical/habitat state differs "+scene)
        req(all(x["light"][k]==y["light"][k] for k in ("SKY","GRADE")) and x["light"]["FOG"]==y["light"]["FOG"],"Unrelated sky multiplier/fog/camera owner differs")
        req(x["key"]==y["key"] and all(x["phase_stage"][k]==y["phase_stage"][k] for k in ("grid","slices","rt","rt_enable","hwgi","gi","vsm","lighting","ray_sun")),"Other actual direct light field differs")
        out[scene]={}
        for shot in (SHOTS+("Shaft",) if scene=="Forest" else SHOTS):
            p,q=x["shots"][shot],y["shots"][shot]
            req(E.close(p["eye"],q["eye"],2.) and E.close(p["rotation"],q["rotation"],.05) and E.close(p["pawn"],q["pawn"],2.) and abs(p["fov"]-q["fov"])<=.01,"Matched actual camera mismatch "+scene+shot)
            for item in (p,q):req(E.sha(Path(item["image"]["path"]))==item["image"]["sha256"],"Actual screenshot changed")
            keys=("method","bias","min","max","shadow","highlight","bloom","fixed_ev")
            req({tuple(d[k] for k in keys) for d in p["eye_readback"]}=={tuple(d[k] for k in keys) for d in q["eye_readback"]},"Other actual final camera owner differs")
            out[scene][shot]={"ray_fog_off":metrics(Path(p["image"]["path"])),"ray_fog_on":metrics(Path(q["image"]["path"])),"actual_raw_scene_control":p["actual_raw_scene"],"actual_raw_scene_injection_on":q["actual_raw_scene"]}
    return {"status":"MATCHED_RAY_FOG_COMPONENT_SETTINGS_GPU_PASS_AND_ART_PENDING","metrics":out,"release_eligible":False,"publication_authority":False,"physical_luminance_claim":False,"art_accepted":False,"annotated_roi_review_required":True,"shaft_visibility_pending_manual_review":True,"sky_multiplier_matched_capture_radiance_not_assumed_equal":True}

def inspect_arm(raw,profile,ev,arm,source,stamp):
    global SOURCE,STAMP
    SOURCE,STAMP=source,stamp
    raw=Path(raw).read_text(errors="strict")
    result=parse_lit(raw,Path(profile),ev,arm)
    result["renderer"]=engine_profile(raw,arm)
    return result


def gpu_pass_window(csv_path,start,end):
    """Review exact Insights GPU timing export in an independently aligned interval.
    Absence is admissible only with real enclosing volumetric-fog frame events.
    This does not derive native frame/trace alignment or prove it from timestamps.
    """
    import csv,statistics
    req(math.isfinite(start) and math.isfinite(end) and 0<=start<end,"Invalid independently aligned trace interval")
    items=[]
    with Path(csv_path).open(newline="",encoding="utf-8-sig") as f:
        reader=csv.DictReader(f)
        req(reader.fieldnames==["ThreadId","ThreadName","TimerId","TimerName","StartTime","EndTime","Duration","Depth"],"Actual Insights GPU CSV schema")
        for r in reader:
            if not r["ThreadName"].startswith("GPU0-"):continue
            t,u,d=map(float,(r["StartTime"],r["EndTime"],r["Duration"]))
            req(all(math.isfinite(v) for v in (t,u,d)) and 0<=t<=u and d>=0 and abs(u-t-d)<1e-6,"Actual GPU timing row malformed")
            if start<=t and u<=end:items.append((r["ThreadName"],r["TimerName"],t,u,d,int(r["Depth"])))
    # UE 5.9 VolumetricFog.cpp actual GPU stat names. Never sum parent and child.
    fog=[r for r in items if r[1]=="VolumetricFog"]
    scope=[r for r in items if r[1]=="VolumetricFog::RaytraceDirLightShadow"]
    dispatch=[r for r in items if r[1]=="RayTracedShadowedDirectionalLight"]
    req(len(fog)>=3 and all(r[4]>0 for r in fog),"GPU trace absent/incomplete: actual fog windows unavailable")
    contains=lambda p,c:p[0]==c[0] and p[2]<=c[2] and c[3]<=p[3] and p[5]<c[5]
    req(all(any(contains(p,c) for p in fog) for c in scope) and all(any(contains(p,c) for p in scope) for c in dispatch),"Actual directional injection scope nesting incomplete")
    covered=sum(any(contains(f,c) for c in dispatch) for f in fog)
    return {"trace_fog_events":len(fog),"injection_scope_events":len(scope),"dispatch_events":len(dispatch),"fog_events_with_dispatch":covered,"dispatch_median_ms":1000*statistics.median(r[4] for r in dispatch) if dispatch else None,"independent_alignment_required":True}

def gpu_pair(off,on):
    req(off["trace_fog_events"]>=3 and on["trace_fog_events"]>=3,"Actual trace unavailable")
    req(off["dispatch_events"]==off["injection_scope_events"]==off["fog_events_with_dispatch"]==0,"Unexpected actual baseline injection")
    req(on["dispatch_events"]==on["injection_scope_events"]==on["trace_fog_events"]==on["fog_events_with_dispatch"],"Actual trial selected direction injection not consistently observed")
    return {"status":"MEASURED_ACTUAL_ALIGNED_DIRECTIONAL_FOG_GPU_PATH_PENDING_ART_REVIEW","off":off,"on":on,"release_eligible":False}
