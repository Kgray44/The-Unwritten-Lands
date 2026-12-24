"""Additional exact-package paired native soaring trial; not a release override."""
import json
import math
import re
import statistics
import sys
import time
import Package as P
import PracticeQualification as Q

NATIVE_MODES=("high-dive","stall-swoop","stall-straight","stall-bank","ridge","ridge-sustain","thermal","thermal-orbit","hitch250","hitch500","expedition","expedition-left","neutral","canopy","calm","collision","fps30","fps60","fps120","fps165","fps165-lowres","thermal-cues")

def diagnostic_modes(job):
    requested=job.get("living_air_diagnostic_modes",["ridge","thermal"])
    if not isinstance(requested,list) or not requested or any(not isinstance(mode,str) or mode not in NATIVE_MODES for mode in requested):
        raise ValueError("Invalid bounded native diagnostic mode list")
    if len(set(requested))!=len(requested):raise ValueError("Duplicate staged diagnostic mode")
    return tuple(requested)

def hitch_evidence(data,requested):
    # Verify the actual component's dt between the test injection and recovery,
    # not merely the requested sleep or a hitch in some unrelated frame.
    inject=data.find(f"LIVING_HITCH_INJECT requested={requested:.3f}")
    recover=data.find(f"LIVING_HITCH_RECOVERED requested={requested:.3f}",max(inject,0))
    if inject<0 or recover<=inject:return None
    dts=[float(x) for x in re.findall(r"LIVING_AIR_HITCH native_dt=(\d+\.\d+)",data[inject:recover])]
    hit=[d for d in dts if requested*.9<=d<=requested*1.25]
    return max(hit) if hit else None

def wall_hitch_evidence(data,requested):
    # Separate real wall delay from engine-clamped simulation time. The raw
    # component band gate above stays intact; never infer a wall measurement
    # from the requested sleep or an arbitrary frame elsewhere in the trace.
    inject=data.find(f"LIVING_HITCH_INJECT requested={requested:.3f}")
    recover=data.find(f"LIVING_HITCH_RECOVERED requested={requested:.3f}",max(inject,0))
    if inject<0 or recover<=inject:return None
    segment=data[inject:recover]
    wall=re.search(r"LIVING_HITCH_WALL actual=(\d+\.\d+) world_cap=(\d+\.\d+) dilation=(\d+\.\d+)",segment)
    step=re.search(r"LIVING_AIR_HITCH native_dt=(\d+\.\d+) accepted=(\d+\.\d+)",segment)
    if not wall or not step:return None
    elapsed,cap,dilation=map(float,wall.groups());component,accepted=map(float,step.groups())
    if not(requested*.9<=elapsed<=requested*1.25 and cap>0 and .999<=dilation<=1.001 and 0<accepted<=.1251):return None
    expected=min(elapsed,cap*dilation)
    if not expected*.9<=component<=expected*1.25:return None
    return {"wall_s":elapsed,"component_s":component,"accepted_s":accepted,"world_cap_s":cap,"engine_capped":cap*dilation<elapsed*.9}

def classify_hitch(r,data,requested):
    r["native_hitch_seconds"]=hitch_evidence(data,requested)
    r["wall_hitch_evidence"]=wall_hitch_evidence(data,requested)
    r["wall_hitch_verified"]=r["status"]=="pass" and r["wall_hitch_evidence"] is not None
    if r["status"]=="pass" and r["native_hitch_seconds"] is None:
        r["status"]="unqualified" if r["wall_hitch_verified"] else "fail"
        r["native_hitch_note"]="Verified wall stall with engine-clamped component step; raw component band remains unqualified." if r["wall_hitch_verified"] else "Recovery observed but actual component delta not within requested band (90-125%). See trace for possible overshoot."
    return r

def expedition_evidence(data):
    start=re.search(r"LIVING_EXPEDITION_START spawn_local=\(([-.\d]+),([-.\d]+)\) goal_local=\(([-.\d]+),([-.\d]+)\) route_m=([.\d]+) launch_yaw=([-.\d]+) branch=(\d)",data)
    dest=re.search(r"LIVING_EXPEDITION_DESTINATION local_m=\(([-.\d]+),([-.\d]+),([-.\d]+)\) branch=(\d) turn_completed=(\d)",data)
    walk=re.search(r"LIVING_EXPEDITION_WALK PASS distance_m=([.\d]+) normal_input=1 teleport=0",data)
    if not start or not walk or not dest or "LIVING_EXPEDITION PASS" not in data or "GENESIS_RETURN" in data[data.find(start.group(0)):]:return None
    if start.group(7)!=dest.group(4) or (int(start.group(7)) and dest.group(5)!="1"):return None
    if float(walk.group(1))<4:return None
    return {"spawn_m":[float(start.group(i)) for i in (1,2)],"launch_m":[float(start.group(i)) for i in (3,4)],"launch_yaw_deg":float(start.group(6)),"walk_m":float(walk.group(1)),"landing_m":[float(dest.group(i)) for i in (1,2,3)],"branch":int(dest.group(4))}

def thin_obstacle_evidence(data):
    arm=data.find("LIVING_THIN_OBSTACLE_ARM actual=1 thickness_cm=2.0")
    folded=data.find("LIVING_THIN_OBSTACLE_RESPONSE folded=1",max(arm,0))
    return arm>=0 and folded>arm and re.search(r"KESTREL_WING_CONTACT sweep panel=\d+ actor=LivingAirThinObstacle component=",data[arm:folded]) is not None

def frame_rate_evidence(data,target):
    samples=[(int(n),float(t)) for n,t in re.findall(r"LIVING_AIR frame=(\d+) [^\n]*? time=(\d+\.\d+)",data)]
    rates=[(b[0]-a[0])/(b[1]-a[1]) for a,b in zip(samples,samples[1:]) if 0<b[0]-a[0]<=30 and 0<b[1]-a[1]<=2.]
    if len(rates)<10:return None
    measured=statistics.median(rates)
    return {"requested_cap_hz":target,"median_component_hz":measured,"intervals":len(rates),"verified_band":target*.9<=measured<=target*1.1}

def thermal_cue_evidence(data):
    pattern=r"LIVING_CUE_PAIR matched=(\d+) mean_delta_m=([-\d.]+) cold_total=([-\d.]+) warm_total=([-\d.]+) cold_thermal=([-\d.]+) warm_thermal=([-\d.]+) ridge=([-\d.]+) camera=.*? natural_slots=1 replay_s=1"
    pair=re.search(pattern,data)
    if not pair or "LIVING_CUE_NATIVE PASS" not in data:return None
    count=int(pair.group(1));delta,cold,warm,coldt,warmt,ridge=map(float,pair.groups()[1:])
    if count<1 or delta<=0 or not .2<=warmt<=1. or warmt-coldt<=.2 or warm<=.1 or warm-cold<=.1:return None
    captured=[tuple(map(int,x)) for x in re.findall(r"LIVING_CUE_CAPTURE arm=(\d+) warm=(\d+) budget=(\d+) actual_file=1",data)]
    if len(captured)!=4 or [(n,a) for n,a,b in captured]!=[(0,0),(1,1),(2,0),(3,1)]:return None
    budgets=[b for n,a,b in captured]
    if not (0<budgets[2]==budgets[3]<budgets[0]==budgets[1]):return None
    return {"matched_natural_particles":count,"mean_delta_m":delta,"cold_total_ms":cold,"warm_total_ms":warm,"cold_thermal_ms":coldt,"warm_thermal_ms":warmt,"ridge_ms":ridge,"full_budget":budgets[0],"low_budget":budgets[2],"visual_review_required":True}

def distinct_landings(a,b):
    if not a or not b or a["branch"]==b["branch"]:return False
    return math.dist(a["launch_m"],b["launch_m"])<=.01 and abs(a["launch_yaw_deg"]-b["launch_yaw_deg"])<=.01 and math.dist(a["landing_m"][:2],b["landing_m"][:2])>=10.

def run_one(job,engine,mode,*,staged=False):
    seq=job["id"];sha=job["sha"]
    engine.player_window();engine.preflight()
    attempt=str(time.time_ns());profile=engine.ROOT/"Tests"/f"WayfinderTest-Kestrel-LivingSoar-{seq}-{attempt}"
    fps=int(mode[3:].split("-")[0]) if mode.startswith("fps") else 60
    resolution=(640,360) if mode.endswith("-lowres") else (1280,720)
    table={"high-dive":("LivingHighDive","LIVING_SWOOP PASS"),"stall-swoop":("LivingSwoop","LIVING_SWOOP PASS"),"stall-straight":("LivingStallStraight","LIVING_STALL_RECOVERY PASS"),"stall-bank":("LivingStallBank","LIVING_STALL_RECOVERY PASS"),"ridge":("LivingSoar","LIVING_SOAR_RIDGE PASS"),"ridge-sustain":("LivingSustain","LIVING_SOAR_SUSTAINED PASS"),"thermal":("LivingThermal","LIVING_SOAR_THERMAL PASS"),"thermal-orbit":("LivingThermalOrbit","LIVING_THERMAL_CIRCLE PASS"),"hitch250":("LivingHitch250","LIVING_HITCH_PASS"),"hitch500":("LivingHitch500","LIVING_HITCH_PASS"),"expedition":("LivingExpedition","LIVING_EXPEDITION PASS"),"expedition-left":("LivingExpeditionLeft","LIVING_EXPEDITION PASS"),"neutral":("LivingNeutralCruise","LIVING_NEUTRAL_CRUISE PASS"),"canopy":("AtmosphereCanopy","LIVING_AIR_CANOPY PASS"),"thermal-cues":("LivingThermalCues","LIVING_CUE_NATIVE PASS"),"calm":("LivingCalm","LIVING_CALM PASS"),"collision":("LivingCollision","LIVING_THIN_OBSTACLE_RESPONSE")}
    selector,token=("LivingNeutralCruise","LIVING_NEUTRAL_CRUISE PASS") if mode.startswith("fps") else table[mode]
    name="Kestrel"+selector+(f"FPS{fps}" if mode.startswith("fps") else "")+("LowRes" if mode.endswith("-lowres") else "")
    r=Q.phase(job,profile,name,"-GenesisKestrelProbe="+selector,token,attempt,engine,fps=fps,resolution=resolution)
    log=engine.LOG/f"{seq:03}-{name}-{attempt}.log"
    data=log.read_text(errors="replace") if log.exists() else ""
    r["sustained_soaring_verified"]=r["status"]=="pass" and "LIVING_SOAR_SUSTAINED PASS" in data
    r["thermal_circle_verified"]=r["status"]=="pass" and "LIVING_THERMAL_CIRCLE PASS" in data
    if mode.startswith("fps"):
        r["native_frame_rate"]=frame_rate_evidence(data,fps)
        if r["native_frame_rate"]:r["native_frame_rate"]["render_resolution"]=list(resolution)
        if r["status"]=="pass" and not (r["native_frame_rate"] or {}).get("verified_band"):
            r["status"]="unqualified";r["native_frame_rate_note"]="Native flight succeeded but the requested frame-rate band was not measured."
    if mode=="thermal-cues":
        r["thermal_cue_evidence"]=thermal_cue_evidence(data)
        if r["status"]=="pass" and not r["thermal_cue_evidence"]:r["status"]="unqualified"
    if mode=="collision":
        r["thin_sweep_verified"]=thin_obstacle_evidence(data)
        if r["status"]=="pass" and not r["thin_sweep_verified"]:r["status"]="fail"
    if mode.startswith("hitch"):
        requested=float(mode.removeprefix("hitch"))/1000.
        classify_hitch(r,data,requested)
    if mode.startswith("expedition"):
        r["ordinary_expedition"]=expedition_evidence(data)
        if r["status"]=="pass" and not r["ordinary_expedition"]:r["status"]="fail"
        if r["status"]=="pass":
            other="expedition-left" if mode=="expedition" else "expedition"
            for receipt in sorted(engine.LOG.glob(f"{seq:03}-LivingAir-{other}-*.json"),reverse=True):
                prior=engine.load(receipt)
                if prior.get("sha")==sha and prior.get("result",{}).get("status")=="pass":
                    r["distinct_landings_verified"]=distinct_landings(r["ordinary_expedition"],prior["result"]["ordinary_expedition"]);break
    engine.write(engine.LOG/f"{seq:03}-LivingAir-{mode}-{attempt}.json",{"id":seq,"sha":sha,"result":r,"staged_diagnostic":staged})
    print(json.dumps(r),flush=True)
    return r

def stage_diagnostics_allowed(job,engine):
    try:
        return (engine.D_ONLY and job.get("living_air_diagnostics") is True and
                engine.load(engine.ACTIVE)==job and engine.load(engine.LATEST)["id"]<job["id"])
    except (KeyError,OSError,TypeError):return False

def qualify_failed_stage(job,engine):
    """Called only by the canonical worker after its exact required gate failed.

    These receipts cannot authorize publication. Use the still-staged exact
    package before retirement to gather independent field evidence.
    """
    if not stage_diagnostics_allowed(job,engine):raise RuntimeError("Exact D-only staged diagnostic authorization required")
    Q.check_manifest(job,engine)
    results=[]
    for mode in diagnostic_modes(job):
        if not stage_diagnostics_allowed(job,engine):raise RuntimeError("Candidate changed during diagnostic")
        result=run_one(job,engine,mode,staged=True);results.append(result)
        if result.get("status")=="yielded":break
    return results

def main():
    if len(sys.argv) not in (3,4) or not P.D_ONLY:raise SystemExit("Usage: LivingAirQualification.py BUILD EXACT_SHA [ridge|ridge-sustain|thermal|thermal-orbit|hitch250|hitch500|expedition|expedition-left|neutral|canopy|calm|collision|fps30|fps60|fps120|fps165|fps165-lowres|thermal-cues] (D-only)")
    mode=sys.argv[3] if len(sys.argv)==4 else "ridge"
    if mode not in NATIVE_MODES:raise ValueError("Unknown native comparison")
    seq=int(sys.argv[1]);sha=sys.argv[2]
    with P.lock("worker"):
        if P.ACTIVE.exists() or P.PENDING.exists():raise RuntimeError("Canonical build owns native qualification")
        job=P.load(P.LATEST)
        if job["id"]!=seq or job["sha"]!=sha or P.load(P.LOG/f"{seq:03}-verified.json")!=job:raise RuntimeError("Exact verified package required")
        Q.check_manifest(job,P)
        r=run_one(job,P,mode)
        return 0 if r["status"]=="pass" else 1

if __name__=="__main__":raise SystemExit(main())
