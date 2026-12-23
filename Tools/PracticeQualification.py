"""Exact-package private practice qualification, after canonical publication.
Never launches against the player's save/profile. Reuses Core's worker lock,
admission, reserve and cooperative player-priority handoff. No launcher edits.
"""
from __future__ import annotations
import json
import math
import os
import re
import subprocess
import sys
import time
from pathlib import Path
import Package as P
import Retention
from Performance.Governor.Handoff import wait_for_phase


def natural_landing_evidence(data):
    """Return measured, unassisted native flight evidence, not a rescue landing."""
    candidate=None
    previous=-1
    rescued=False
    landing=None
    rejects=rescues=0
    result=None
    for line in data.splitlines():
        if "LogTemp: Display: KESTREL_NATURAL candidate=" in line:
            match=re.search(r"KESTREL_NATURAL candidate=(\d+)\s",line)
            if not match or result is not None or candidate is not None:return None
            candidate=int(match.group(1))
            if candidate<=previous:return None
            previous=candidate;rescued=False;landing=None
        elif "LogTemp: Display: GENESIS_RETURN " in line and candidate is not None and result is None:
            rescued=True
        elif "LogTemp: Display: KESTREL_NATURAL rejected candidate=" in line:
            match=re.search(r"KESTREL_NATURAL rejected candidate=(\d+)\s",line)
            if not match or candidate is None or candidate!=int(match.group(1)) or result is not None:return None
            rejects+=1;rescues+=int(rescued);candidate=None;landing=None
        elif "LogTemp: Display: KESTREL_NATURAL landing " in line:
            if candidate is None or landing is not None or result is not None:return None
            match=re.search(r"KESTREL_NATURAL landing range_m=(\d+(?:\.\d+)?) seconds=(\d+(?:\.\d+)?) loaded_seconds=(\d+(?:\.\d+)?)\s*$",line)
            if not match:return None
            distance,seconds,loaded=map(float,match.groups())
            if not (all(map(math.isfinite,(distance,seconds,loaded))) and distance>=12 and seconds>=2 and 1<=loaded<=seconds+.25):return None
            landing=(distance,seconds,loaded)
        elif "LogTemp: Display: KESTREL_NATURAL PASS " in line:
            if result is not None or candidate is None or rescued or landing is None:return None
            distance,seconds,loaded=landing
            result={"candidate":candidate,"range_m":distance,"airborne_seconds":seconds,"loaded_seconds":loaded,
                    "rejected_attempts":rejects,"rescued_attempts":rescues,"unassisted":True}
    return result


def natural_landing_verified(data):
    return natural_landing_evidence(data) is not None


# A native glider safety fold on a >250 ms real frame invalidates an
# otherwise uncontaminated physical measurement. Retry only these documented
# causal failure modes, never a general product failure or an incomplete log.
HITCH_FAILURES={
    "KestrelCruise":"sustained glide did not outperform matched folded descent",
    "KestrelFlare":"native manual flare not witnessed",
    "KestrelFlight":"wing never loaded or no physical lift",
}
MAX_HITCH_RETRIES=2


def frame_hitch_retryable(name,data,exact,code):
    expected=HITCH_FAILURES.get(name)
    if not expected or not exact or code!=0 or "LogExit: Exiting." not in data or any(t in data for t in ("Fatal error","GENESIS_SMOKE YIELD")):
        return False
    fold=False
    for line in data.splitlines():
        if "LogTemp: Display: KESTREL_FOLD unsafe frame delta=" in line:
            m=re.search(r"KESTREL_FOLD unsafe frame delta=(\d+\.\d+)\s*$",line)
            fold=fold or bool(m and float(m.group(1))>.25)
        if "LogTemp: Display: KESTREL_NATIVE_PROBE FAIL " in line:
            return fold and ("KESTREL_NATIVE_PROBE FAIL "+expected) in line
    return False


def phase(job, profile, name, arg, token, attempt, engine=P, *, fps=60, resolution=(1280,720), editor_project=None):
    """Run one actual native feature probe; fail closed on interruption."""
    if type(fps) is not int or fps not in (30,60,120,165):raise ValueError("Unsupported native frame-rate cap")
    if resolution not in ((1280,720),(640,360)):raise ValueError("Unsupported isolated native resolution")
    tag=f"{job['id']:03}-{name}-{attempt}"
    log=engine.LOG/f"{tag}.log"
    out_path=engine.LOG/f"{tag}.process.log"
    signal=engine.LOG/f"{tag}.yield"
    exe=engine.SLOTS/str(job['id'])/"Windows/UnwrittenLands.exe"
    launch=[exe]
    if editor_project is not None:
        if editor_project!=engine.SRC/"UnwrittenLands.uproject" or not editor_project.is_file():
            raise RuntimeError("Exact private editor project required")
        launch=[engine.UE/"Engine/Binaries/Win64/UnrealEditor.exe",editor_project,job["map"],
                "-game","-NoLiveCoding","-NoAutoRecompile","-NoP4","-NoRestoreOpenAssets"]
    if (profile.parent!=engine.ROOT/"Tests" or not profile.name.startswith("WayfinderTest-")
            or profile.resolve()!=profile or any(x.exists() for x in (log,out_path,signal))):
        raise RuntimeError("Private fresh probe evidence required")
    env={**os.environ,"UNWRITTEN_REVIEW_ROOT":str(engine.ROOT),"UNWRITTEN_SMOKE_SIGNAL":str(signal)}
    args=[*launch,"-unattended","-RenderOffscreen","-NoSound","-nosplash","-SaveToUserDir","-WaymarkTest","-WayfinderSkipFront","-GenesisPackageSmoke",f"-ResX={resolution[0]}",f"-ResY={resolution[1]}","-Windowed",f"-ExecCmds=t.MaxFPS {fps}",f"-UserDir={profile}",f"-abslog={log}",arg]
    started=time.monotonic()
    with out_path.open("xb") as out:
        child=engine.start_phase(args,out,env=env)
        def renewal():
            engine.preflight()
            if time.monotonic()-started>(240 if name in ("KestrelLivingSoar","KestrelLivingSustain","KestrelLivingThermal","KestrelLivingThermalOrbit","KestrelLivingExpedition","KestrelLivingExpeditionLeft","KestrelAtmosphereCanopy","KestrelLivingThermalCues","KestrelLivingSwoop","KestrelLivingHighDive","KestrelLivingStallStraight","KestrelLivingStallBank") else 150):raise TimeoutError("Native probe exceeded bounded deadline")
        try:code,overlap=wait_for_phase(child,lambda:engine.playing(review_pid=child.pid),lambda:signal.touch(exist_ok=False),renewal)
        except Exception:
            # Only the admitted child, never another game process or a user lease.
            signal.touch(exist_ok=True)
            try:child.wait(timeout=15)
            except subprocess.TimeoutExpired:
                if child.poll() is None:child.terminate();child.wait(timeout=10)
            raise
    data=log.read_text(errors="replace") if log.is_file() else ""
    elapsed=round(time.monotonic()-started,3)
    if code==75 or overlap:return {"name":name,"status":"yielded","profile":str(profile),"log":str(log),"duration_seconds":elapsed}
    exact=engine.matches_build(data,job)
    ok=(code==0 and exact and token in data and "LogExit: Exiting." in data and "Fatal error" not in data and "GENESIS_SMOKE YIELD" not in data and
        "KESTREL_NATIVE_PROBE FAIL " not in data and "Ensure condition failed" not in data)
    evidence={"duration_seconds":elapsed,"runtime":"editor_game" if editor_project is not None else "package"}
    # Native editor exits 1 for an explicit probe failure; bootstraps may
    # swallow it. Normalize only the exact, explicit editor failure for this
    # existing narrowly scoped frame-hitch classifier.
    hitch_code=0 if editor_project is not None and code==1 and "KESTREL_NATIVE_PROBE FAIL " in data else code
    if not ok and frame_hitch_retryable(name,data,exact,hitch_code):
        evidence["retry_reason"]="unsafe_frame_delta"
    if name=="KestrelFlare":
        ok=ok and flare_success(data,arg=="-GenesisKestrelProbe=FlareCalm")
    if name=="KestrelNatural":
        evidence["natural_landing"]=natural_landing_evidence(data)
        evidence["natural_landing_verified"]=evidence["natural_landing"] is not None
        ok=ok and evidence["natural_landing_verified"]
    if name in ("KestrelStallStraight","KestrelStallBank"):
        evidence["stall_witness"]=stall_witness(data,name=="KestrelStallBank")
        ok=ok and evidence["stall_witness"] is not None
    return {"name":name,"status":"pass" if ok else "fail","exit":code,"profile":str(profile),"log":str(log),"token":token,**evidence}


def flare_success(data, calm):
    """A rendered flare marker alone cannot pass after a later native failure."""
    return ("KESTREL_FLARE PASS" in data and
            "KESTREL_NATIVE_PROBE PASS sustained controlled flight" in data and
            "KESTREL_NATIVE_PROBE FAIL" not in data and
            (not calm or "LIVING_CALM PASS" in data))


PLANS=[("KestrelAtmosphere","Kestrel-Atmosphere","-GenesisKestrelProbe=Atmosphere","LIVING_AIR_SURVEY PASS"),
       ("KestrelCruise","Kestrel-Cruise","-GenesisKestrelProbe=Cruise","KESTREL_CRUISE PASS"),
       ("KestrelFlare","Kestrel-Flare","-GenesisKestrelProbe=FlareCalm","KESTREL_FLARE PASS"),
       ("KestrelNatural","Kestrel-Natural","-GenesisKestrelProbe=Natural","KESTREL_NATURAL PASS"),
       ("KestrelBank","Kestrel-Bank","-GenesisKestrelProbe=Bank","KESTREL_BANK PASS"),
       ("KestrelWearable","Kestrel-Wearable","-GenesisKestrelProbe=Wearable","KESTREL_WEARABLE PASS"),
       ("KestrelMouse","Kestrel-Mouse","-GenesisKestrelProbe=Mouse","KESTREL_MOUSE PASS"),
       ("MaterialWrite","Material","-GenesisMaterialJournal=Write","MATERIAL_NATIVE_PROBE Write PASS"),
       ("MaterialRead","Material","-GenesisMaterialJournal=Read","MATERIAL_NATIVE_PROBE Read PASS"),
       ("KestrelFlight","Kestrel","-GenesisKestrelProbe","KESTREL_NATIVE_PROBE PASS"),
       ("KestrelLowJump","Kestrel-LowJump","-GenesisKestrelProbe=LowJump","KESTREL_LOW_JUMP PASS"),
       ("QuartermasterBank","Quartermaster","-GenesisQuartermasterProbe","QUARTERMASTER_NATIVE_PROBE PASS"),
       ("QuartermasterResume","Quartermaster","-GenesisQuartermasterProbe=Resume","QUARTERMASTER_NATIVE_PROBE PASS"),
       ("ArtisanBasket","Artisan","-GenesisArtisanBasketProbe","ARTISAN_BASKET_NATIVE_PROBE PASS"),
       ("ArtisanResume","Artisan","-GenesisArtisanBasketProbe=Resume","ARTISAN_BASKET_NATIVE_PROBE PASS RESUME")]


STALL_PLANS=[("KestrelStallStraight","Kestrel-StallStraight","-GenesisKestrelProbe=LivingStallStraight","LIVING_STALL_RECOVERY PASS"),
             ("KestrelStallBank","Kestrel-StallBank","-GenesisKestrelProbe=LivingStallBank","LIVING_STALL_RECOVERY PASS")]
def plans_for(job):
    return PLANS[:4]+STALL_PLANS+PLANS[4:] if job.get("stall_witness_gate") else PLANS

def stall_witness(data,bank):
    rows=re.findall(r"LIVING_STALL_WITNESS turn=(\d) release=(\d) bank_release=(\d) after_s=([.\d]+) zero_s=([.\d]+) alpha_max=([.\d]+) bank_max=([.\d]+) recovery_s=([.\d]+) vertical_air=([.\d]+) range_m=([.\d]+)",data)
    if not rows or "LIVING_STALL_RECOVERY PASS" not in data:return None
    turn,release,bank_release=map(int,rows[-1][:3]);after,zero,alpha,angle,recovery,wind,distance=map(float,rows[-1][3:])
    if turn!=int(bank) or release!=1 or (bank and (bank_release!=1 or angle<=12)) or after<3 or zero>.55 or alpha>=55 or wind<=.2 or distance<=25:return None
    return {"turn":bool(turn),"after_seconds":after,"zero_lift_seconds":zero,"max_alpha_deg":alpha,"max_bank_deg":angle,"recovery_seconds":recovery,"max_vertical_air_ms":wind,"range_m":distance}

def valid_stall_receipt(result,bank):
    try:
        r=result["stall_witness"]
        return r["turn"] is bank and r["after_seconds"]>=3 and r["zero_lift_seconds"]<=.55 and r["max_alpha_deg"]<55 and (not bank or r["max_bank_deg"]>12) and r["max_vertical_air_ms"]>.2 and r["range_m"]>25
    except (KeyError,TypeError):return False

def valid_natural_receipt(result):
    try:
        m=result["natural_landing"]
        candidate,rejected,rescued=(m["candidate"],m["rejected_attempts"],m["rescued_attempts"])
        distance,seconds,loaded=(m["range_m"],m["airborne_seconds"],m["loaded_seconds"])
        return (result["natural_landing_verified"] is True and m["unassisted"] is True
                and all(type(x) is int for x in (candidate,rejected,rescued))
                and 0<=rescued<=rejected<=candidate
                and all(type(x) in (int,float) and math.isfinite(x) for x in (distance,seconds,loaded))
                and distance>=12 and seconds>=2 and 1<=loaded<=seconds+.25)
    except (KeyError,TypeError,OverflowError):
        return False


def proof_passed(job, proof):
    try:
        return (proof["id"]==job["id"] and proof["sha"]==job["sha"] and
                [r["name"] for r in proof["results"]]==[plan[0] for plan in plans_for(job)] and
                all(r["status"]=="pass" and r.get("exit")==0 and r.get("token")==plan[3] and (plan[0]!="KestrelNatural" or valid_natural_receipt(r)) and (plan[0] not in ("KestrelStallStraight","KestrelStallBank") or valid_stall_receipt(r,plan[0]=="KestrelStallBank")) for r,plan in zip(proof["results"],plans_for(job))))
    except (KeyError, TypeError, AttributeError):
        return False


def run_phase(job,engine,name,profile_name,arg,token,attempt,profile,staged,record_retry):
    result=phase(job,profile,name,arg,token,attempt,engine)
    for index in range(1,MAX_HITCH_RETRIES+1):
        if not staged or name not in HITCH_FAILURES or result.get("status")!="fail" or result.get("retry_reason")!="unsafe_frame_delta":break
        record_retry(result)  # atomically retain original evidence before restarting
        engine.player_window();engine.preflight()
        if engine.load(engine.ACTIVE)!=job:raise RuntimeError("Build changed during frame-hitch retry")
        suffix=f"{attempt}-hitch{index}"
        fresh=engine.ROOT/"Tests"/f"WayfinderTest-{profile_name}-{job['id']}-{suffix}"
        if fresh.exists():raise RuntimeError("Fresh isolated retry profile required")
        result=phase(job,fresh,name,arg,token,suffix,engine)
    return result

def retryable_flare_route(data):
    # Only an actual, isolated terrain/landing qualification failure can
    # justify another surveyed route. Infrastructure, assertion, manifest,
    # unrelated fidelity and interruption failures never get a retry here.
    route=("flare terrain-normal touchdown too hard or insufficient control",
           "shore recovery interrupted the actual matched flight or landing",
           "cruise did not establish walkable dry terrain contact outside deck",
           "cruise failed to reach landing")
    # Actual 248 widened Sparrow's wing hit a tree as landing input
    # was armed, before the legitimate late flare pulse. This is a
    # route-specific obstruction, not evidence of working flare physics.
    # Permit another independently ranked route only with ordered,
    # actual swept-panel contact and the corresponding safety fold.
    obstacle = re.search(
        r"KESTREL_FLARE input S[^\n]*\n[\s\S]*?"
        r"KESTREL_WING_CONTACT sweep panel=\d+ actor=Island_0 component=HierarchicalInstancedStaticMeshComponent_\d+[^\n]*\n[\s\S]*?"
        r"KESTREL_FOLD proposal=1 pose_clear=0[^\n]*\n[\s\S]*?"
        r"KESTREL_NATIVE_PROBE FAIL native manual flare not witnessed",data)
    return ("KESTREL_FLARE selected_route ordinal=" in data and
            (any("KESTREL_NATIVE_PROBE FAIL "+reason in data for reason in route) or obstacle is not None) and
            "LogExit: Exiting." in data and "Fatal error" not in data and "GENESIS_SMOKE YIELD" not in data)

def run_probes(job, engine, *, staged=False):
    seq=job["id"];attempt=str(time.time_ns());results=[]
    report=engine.LOG/f"{seq:03}-PracticeQualification-{attempt}.json"
    proof={"id":seq,"sha":job["sha"],"results":results,"staged":staged,"interrupted_attempts":[]}
    def record_retry(result):
        proof["interrupted_attempts"].append(result)
        print(json.dumps({"retrying_after":result}),flush=True)
        engine.write(report,proof)
    engine.player_window();engine.preflight()
    for name,profile_name,arg,token in plans_for(job):
        expected=engine.ACTIVE if staged else engine.LATEST
        if engine.load(expected)!=job:raise RuntimeError("Build changed during probe")
        profile=engine.ROOT/"Tests"/f"WayfinderTest-{profile_name}-{seq}-{attempt}"
        result=None
        if name in ("MaterialRead","QuartermasterResume","ArtisanResume"):
            previous_name={"MaterialRead":"MaterialWrite","QuartermasterResume":"QuartermasterBank","ArtisanResume":"ArtisanBasket"}[name]
            previous=next((r for r in results if r["name"]==previous_name),{})
            folder="QuartermasterPractice" if name=="QuartermasterResume" else "MaterialPractice"
            if previous.get("status")!="pass":result={"name":name,"status":"skipped","reason":"Initial native probe did not pass"}
            elif not (profile/"Saved"/folder).is_dir():result={"name":name,"status":"fail","reason":"Resolved receipt folder missing"}
        elif profile.exists():raise RuntimeError("Fresh isolated profile required")
        if result is None:
            try:result=run_phase(job,engine,name,profile_name,arg,token,attempt,profile,staged,record_retry)
            except Exception as exc:
                result={"name":name,"status":"fail","error":str(exc)}
                if staged:
                    results.append(result);engine.write(report,proof);raise
        if name=="KestrelFlare":
            attempts=[]
            for ordinal in (1,2):
                if result.get("status")!="fail" or result.get("exit")!=0 or not result.get("log"):break
                native=Path(result["log"]).read_text(errors="replace")
                if not engine.matches_build(native,job) or not retryable_flare_route(native):break
                # Natural-weather alternatives are only justified for an actual
                # obstructed fixture, not an unobstructed calm failure.
                if " calm=1" in native and not ("KESTREL_WING_CONTACT sweep" in native and "pose_clear=0" in native):break
                attempts.append(result);record_retry(result)
                if engine.load(expected)!=job:raise RuntimeError("Build changed during alternate flare route")
                alt_profile=engine.ROOT/"Tests"/f"WayfinderTest-{profile_name}Alt{ordinal}-{seq}-{attempt}"
                if alt_profile.exists():raise RuntimeError("Fresh alternate flare profile required")
                result=phase(job,alt_profile,name,f"-GenesisKestrelProbe=FlareAlt{ordinal}",token,f"{attempt}-alt{ordinal}",engine)
            if attempts:result["prior_flare_route_attempts"]=attempts
        print(json.dumps(result),flush=True);results.append(result);engine.write(report,proof)
        if result["status"]=="yielded" or (staged and result["status"]!="pass"):break
    return proof


def check_manifest(job, engine):
    seq=job["id"];slot=engine.SLOTS/str(seq)
    if engine.load(slot/"receipt.json")!=job:raise RuntimeError("Slot receipt differs from requested job")
    if engine.load(engine.LOG/f"{seq:03}-files.json")!=Retention.manifest(slot):raise RuntimeError("Staged manifest differs from recorded build")


def qualify_staged(job, engine):
    """Called only by the canonical worker while it owns the existing exclusive lock.
    Never resets the worker's observed C: budget and never edits the live pointer.
    Actual failures reject publication; interrupted phases preserve their evidence.
    """
    if not engine.D_ONLY or engine.load(engine.ACTIVE)!=job or engine.load(engine.LATEST)["id"]>=job["id"]:
        raise RuntimeError("Exact active D-focused staged candidate required")
    seq=job["id"];gate=engine.LOG/f"{seq:03}-practice-gate.json"
    check_manifest(job,engine)
    if gate.exists():
        if not proof_passed(job,engine.load(gate)):raise RuntimeError("Existing practice gate receipt invalid")
        return True
    while True:
        proof=run_probes(job,engine,staged=True)
        if any(r["status"]=="yielded" for r in proof["results"]):
            print("Practice qualification yielded to player. Restarting in fresh private profiles after play.",flush=True)
            engine.player_window()
            continue
        if not proof_passed(job,proof):return False
        check_manifest(job,engine)
        engine.write(gate,proof)
        return True


def qualify(seq, sha):
    if not P.D_ONLY:raise RuntimeError("D-focused profile required")
    if not re.fullmatch(r"[a-f0-9]{40}",sha):raise ValueError("Expected exact revision")
    job=P.load(P.LATEST)
    if job["id"]!=seq or job["sha"]!=sha or P.load(P.LOG/f"{seq:03}-verified.json")!=job:
        raise RuntimeError("Exact published build and verified receipt required")
    with P.lock("worker"):
        if P.PENDING.exists() or P.ACTIVE.exists():raise RuntimeError("Canonical build queue has priority")
        check_manifest(job,P)
        return proof_passed(job,run_probes(job,P))


if __name__=="__main__":
    if len(sys.argv)!=3:raise SystemExit("Usage: PracticeQualification.py BUILD EXACT_SHA")
    raise SystemExit(0 if qualify(int(sys.argv[1]),sys.argv[2]) else 1)
