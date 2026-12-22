"""Exact-package private practice qualification, after canonical publication.
Never launches against the player's save/profile. Reuses Core's worker lock,
admission, reserve and cooperative player-priority handoff. No launcher edits.
"""
from __future__ import annotations
import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path
import Package as P
import Retention
from Performance.Governor.Handoff import wait_for_phase


def phase(job, profile, name, arg, token, attempt):
    """Run one actual native feature probe; fail closed on interruption."""
    tag=f"{job['id']:03}-{name}-{attempt}"
    log=P.LOG/f"{tag}.log"
    out_path=P.LOG/f"{tag}.process.log"
    signal=P.LOG/f"{tag}.yield"
    exe=P.SLOTS/str(job['id'])/"Windows/UnwrittenLands.exe"
    if (profile.parent!=P.ROOT/"Tests" or not profile.name.startswith("WayfinderTest-")
            or profile.resolve()!=profile or any(x.exists() for x in (log,out_path,signal))):
        raise RuntimeError("Private fresh probe evidence required")
    env={**os.environ,"UNWRITTEN_REVIEW_ROOT":str(P.ROOT),"UNWRITTEN_SMOKE_SIGNAL":str(signal)}
    args=[exe,"-unattended","-RenderOffscreen","-NoSound","-nosplash","-SaveToUserDir","-WaymarkTest","-WayfinderSkipFront","-GenesisPackageSmoke","-ResX=1280","-ResY=720","-Windowed","-ExecCmds=t.MaxFPS 60",f"-UserDir={profile}",f"-abslog={log}",arg]
    started=time.monotonic()
    with out_path.open("xb") as out:
        child=P.start_phase(args,out,env=env)
        def renewal():
            P.preflight()
            if time.monotonic()-started>150:raise TimeoutError("Probe exceeded two and a half minutes")
        try:code,overlap=wait_for_phase(child,lambda:P.playing(review_pid=child.pid),lambda:signal.touch(exist_ok=False),renewal)
        except Exception:
            # Only the admitted child, never another game process or a user lease.
            signal.touch(exist_ok=True)
            try:child.wait(timeout=15)
            except subprocess.TimeoutExpired:
                if child.poll() is None:child.terminate();child.wait(timeout=10)
            raise
    data=log.read_text(errors="replace") if log.is_file() else ""
    if code==75 or overlap:return {"name":name,"status":"yielded","profile":str(profile),"log":str(log)}
    ok=(code==0 and P.matches_build(data,job) and token in data and "LogExit: Exiting." in data and "Fatal error" not in data and "GENESIS_SMOKE YIELD" not in data)
    return {"name":name,"status":"pass" if ok else "fail","exit":code,"profile":str(profile),"log":str(log),"token":token}


def qualify(seq, sha):
    if not P.D_ONLY:raise RuntimeError("D-focused profile required")
    if not re.fullmatch(r"[a-f0-9]{40}",sha):raise ValueError("Expected exact revision")
    job=P.load(P.LATEST); slot=P.SLOTS/str(seq)
    if job['id']!=seq or job['sha']!=sha or P.load(slot/"receipt.json")!=job or P.load(P.LOG/f"{seq:03}-verified.json")!=job:
        raise RuntimeError("Exact published build and verified receipt required")
    if P.load(P.LOG/f"{seq:03}-files.json")!=Retention.manifest(slot):raise RuntimeError("Staged manifest differs from verified build")
    attempt=str(time.time_ns());results=[];report=P.LOG/f"{seq:03}-PracticeQualification-{attempt}.json"
    with P.lock("worker"):
        if P.PENDING.exists() or P.ACTIVE.exists():raise RuntimeError("Canonical build queue has priority")
        P.player_window();P.preflight()
        plans=[("MaterialWrite","Material","-GenesisMaterialJournal=Write","MATERIAL_NATIVE_PROBE Write PASS"),
               ("MaterialRead","Material","-GenesisMaterialJournal=Read","MATERIAL_NATIVE_PROBE Read PASS"),
               ("KestrelFlight","Kestrel","-GenesisKestrelProbe","KESTREL_NATIVE_PROBE PASS"),
               ("QuartermasterBank","Quartermaster","-GenesisQuartermasterProbe","QUARTERMASTER_NATIVE_PROBE PASS"),
               ("QuartermasterResume","Quartermaster","-GenesisQuartermasterProbe=Resume","QUARTERMASTER_NATIVE_PROBE PASS"),
               ("ArtisanBasket","Artisan","-GenesisArtisanBasketProbe","ARTISAN_BASKET_NATIVE_PROBE PASS")]
        for name,profile_name,arg,token in plans:
            if P.load(P.LATEST)!=job:raise RuntimeError("Build changed during probe")
            profile=P.ROOT/"Tests"/f"WayfinderTest-{profile_name}-{seq}-{attempt}"
            if name=="MaterialRead":
                if results[0]['status']!="pass":results.append({"name":name,"status":"skipped","reason":"Material write did not pass"});continue
                if not (profile/"Saved/MaterialPractice").is_dir():results.append({"name":name,"status":"fail","reason":"Resolved journal folder missing"});continue
            elif name=="QuartermasterResume":
                previous=next((r for r in results if r["name"]=="QuartermasterBank"),{})
                if previous.get("status")!="pass":results.append({"name":name,"status":"skipped","reason":"First delivery did not pass"});continue
                if not (profile/"Saved/QuartermasterPractice").is_dir():results.append({"name":name,"status":"fail","reason":"Resolved delivery receipt folder missing"});continue
            elif profile.exists():raise RuntimeError("Fresh isolated profile required")
            try:result=phase(job,profile,name,arg,token,attempt)
            except Exception as exc:result={"name":name,"status":"fail","error":str(exc)}
            print(json.dumps(result),flush=True);results.append(result);P.write(report,{"id":seq,"sha":sha,"results":results})
            if result['status']=="yielded":break
    return all(r['status']=="pass" for r in results) and len(results)==len(plans)


if __name__=="__main__":
    if len(sys.argv)!=3:raise SystemExit("Usage: PracticeQualification.py BUILD EXACT_SHA")
    raise SystemExit(0 if qualify(int(sys.argv[1]),sys.argv[2]) else 1)
