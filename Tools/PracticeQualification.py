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


def natural_landing_verified(data):
    """Require the last successful native trial to land without a shore teleport.

    A rescue can move the avatar onto a valid dry floor. A dry-contact test by
    itself cannot establish a continuous, successful glider landing.
    """
    candidate=False
    rescued=False
    landing=None
    passed=False
    for line in data.splitlines():
        if "LogTemp: Display: KESTREL_NATURAL candidate=" in line:
            if passed:return False
            candidate=True;rescued=False;landing=None
        elif "LogTemp: Display: GENESIS_RETURN " in line and candidate and not passed:
            rescued=True
        elif "LogTemp: Display: KESTREL_NATURAL rejected candidate=" in line:
            if passed:return False
            candidate=False;landing=None
        elif "LogTemp: Display: KESTREL_NATURAL landing " in line:
            if not candidate or landing is not None or passed:return False
            match=re.search(r"KESTREL_NATURAL landing range_m=(\d+(?:\.\d+)?) seconds=(\d+(?:\.\d+)?) loaded_seconds=(\d+(?:\.\d+)?)\s*$",line)
            if not match:return False
            distance,seconds,loaded=map(float,match.groups())
            landing=all(map(math.isfinite,(distance,seconds,loaded))) and distance>=12 and seconds>=2 and 1<=loaded<=seconds+.25
        elif "LogTemp: Display: KESTREL_NATURAL PASS " in line:
            if passed or not candidate or rescued or landing is not True:return False
            passed=True
    return passed


def phase(job, profile, name, arg, token, attempt, engine=P):
    """Run one actual native feature probe; fail closed on interruption."""
    tag=f"{job['id']:03}-{name}-{attempt}"
    log=engine.LOG/f"{tag}.log"
    out_path=engine.LOG/f"{tag}.process.log"
    signal=engine.LOG/f"{tag}.yield"
    exe=engine.SLOTS/str(job['id'])/"Windows/UnwrittenLands.exe"
    if (profile.parent!=engine.ROOT/"Tests" or not profile.name.startswith("WayfinderTest-")
            or profile.resolve()!=profile or any(x.exists() for x in (log,out_path,signal))):
        raise RuntimeError("Private fresh probe evidence required")
    env={**os.environ,"UNWRITTEN_REVIEW_ROOT":str(engine.ROOT),"UNWRITTEN_SMOKE_SIGNAL":str(signal)}
    args=[exe,"-unattended","-RenderOffscreen","-NoSound","-nosplash","-SaveToUserDir","-WaymarkTest","-WayfinderSkipFront","-GenesisPackageSmoke","-ResX=1280","-ResY=720","-Windowed","-ExecCmds=t.MaxFPS 60",f"-UserDir={profile}",f"-abslog={log}",arg]
    started=time.monotonic()
    with out_path.open("xb") as out:
        child=engine.start_phase(args,out,env=env)
        def renewal():
            engine.preflight()
            if time.monotonic()-started>150:raise TimeoutError("Probe exceeded two and a half minutes")
        try:code,overlap=wait_for_phase(child,lambda:engine.playing(review_pid=child.pid),lambda:signal.touch(exist_ok=False),renewal)
        except Exception:
            # Only the admitted child, never another game process or a user lease.
            signal.touch(exist_ok=True)
            try:child.wait(timeout=15)
            except subprocess.TimeoutExpired:
                if child.poll() is None:child.terminate();child.wait(timeout=10)
            raise
    data=log.read_text(errors="replace") if log.is_file() else ""
    if code==75 or overlap:return {"name":name,"status":"yielded","profile":str(profile),"log":str(log)}
    ok=(code==0 and engine.matches_build(data,job) and token in data and "LogExit: Exiting." in data and "Fatal error" not in data and "GENESIS_SMOKE YIELD" not in data)
    evidence={}
    if name=="KestrelNatural":
        evidence["natural_landing_verified"]=natural_landing_verified(data)
        ok=ok and evidence["natural_landing_verified"]
    return {"name":name,"status":"pass" if ok else "fail","exit":code,"profile":str(profile),"log":str(log),"token":token,**evidence}


PLANS=[("KestrelCruise","Kestrel-Cruise","-GenesisKestrelProbe=Cruise","KESTREL_CRUISE PASS"),
       ("KestrelFlare","Kestrel-Flare","-GenesisKestrelProbe=Flare","KESTREL_FLARE PASS"),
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


def proof_passed(job, proof):
    try:
        return (proof["id"]==job["id"] and proof["sha"]==job["sha"] and
                [r["name"] for r in proof["results"]]==[plan[0] for plan in PLANS] and
                all(r["status"]=="pass" and r.get("exit")==0 and r.get("token")==plan[3] and (plan[0]!="KestrelNatural" or r.get("natural_landing_verified") is True) for r,plan in zip(proof["results"],PLANS)))
    except (KeyError, TypeError, AttributeError):
        return False


def run_probes(job, engine, *, staged=False):
    seq=job["id"];attempt=str(time.time_ns());results=[]
    report=engine.LOG/f"{seq:03}-PracticeQualification-{attempt}.json"
    proof={"id":seq,"sha":job["sha"],"results":results,"staged":staged}
    engine.player_window();engine.preflight()
    for name,profile_name,arg,token in PLANS:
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
            try:result=phase(job,profile,name,arg,token,attempt,engine)
            except Exception as exc:
                result={"name":name,"status":"fail","error":str(exc)}
                if staged:
                    results.append(result);engine.write(report,proof);raise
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
