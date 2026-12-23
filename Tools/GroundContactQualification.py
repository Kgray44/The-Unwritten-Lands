"""Exact Windows packaged ground-contact qualification. Never publishes.
Run from the canonical repository under its D-focused package policy.
"""
from __future__ import annotations
import contextlib
import hashlib
import io
import json
import math
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import time
import types

WITNESS="Tests/Verdant/Zephyr/GroundContactWitness.py"
WEATHERS=("dry","wet")
REPO=Path(__file__).resolve().parents[1]

def digest(path):
    h=hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda:stream.read(1024**2),b""):h.update(block)
    return h.hexdigest()

def exact_job(job, engine, *, staged):
    """Only canonical current stage, or exact latest verified publication."""
    try:
        seq=job["id"];revision=job["sha"];receipt=job["lantern_private"]["receipt_sha256"]
        if (not engine.D_ONLY or type(seq) is not int or seq<1 or
                not re.fullmatch("[a-f0-9]{40}",revision) or not re.fullmatch("[a-f0-9]{64}",receipt)):
            return False
        latest=engine.load(engine.LATEST)
        if staged:
            return engine.ACTIVE.exists() and engine.load(engine.ACTIVE)==job and latest["id"]<seq
        return not engine.ACTIVE.exists() and not engine.PENDING.exists() and latest==job and engine.load(engine.LOG/f"{seq:03}-verified.json")==job
    except (OSError,KeyError,TypeError,ValueError):return False

def require_job(job,engine,staged):
    if not exact_job(job,engine,staged=staged):
        raise RuntimeError("Ground qualification requires the exact authorized D-focused package")

def private_path(parent,path):
    if (path.parent!=parent or path.resolve()!=parent.resolve()/path.name or
            path.is_symlink() or getattr(path,"is_junction",lambda:False)()):
        raise RuntimeError("Unsafe private ground qualification path")
    return path

def paths(job,engine,weather,attempt):
    if weather not in WEATHERS or not re.fullmatch(r"[0-9]{10,24}",attempt):
        raise ValueError("Invalid ground qualification attempt")
    tag=f"{job['id']:03}-GroundContact-{weather}-{attempt}"
    profile=engine.ROOT/"Tests"/f"BookRoute-LanternGroundContact-{weather}-{job['id']}-{attempt}"
    return {"profile":private_path(engine.ROOT/"Tests",profile),
            **{name:private_path(engine.LOG,engine.LOG/(tag+suffix)) for name,suffix in
                (("log",".log"),("process",".process.log"),("signal",".yield"))}}

def witness_source(job,repo=REPO):
    if not __debug__:raise RuntimeError("Ground witness assertions must be enabled")
    blob=subprocess.check_output(["git","show",job["sha"]+":"+WITNESS],cwd=repo)
    mod=types.ModuleType("exact_ground_witness")
    mod.__file__=str(repo/WITNESS)
    exec(compile(blob,mod.__file__,"exec"),mod.__dict__)
    return blob,mod

def route(blob,weather):
    if weather not in WEATHERS:raise ValueError("Unsupported weather")
    commands=subprocess.check_output([sys.executable,"-B","-","--route","--edition","twin","--weather",weather],
                                     input=blob).decode().strip()
    actions=commands.split(",")
    if not actions or any(not re.fullmatch(r"\d+:(?:Genesis\.BookRoute Lantern\w+|Input\.[+-]key [WASD]|Shot)",x) for x in actions):
        raise RuntimeError("Unexpected exact-revision route instruction")
    frames=[int(x.split(":",1)[0]) for x in actions]
    if frames!=sorted(set(frames)) or frames[-1]>6000 or not any(x.endswith("LanternGround"+weather.title()) for x in actions):
        raise RuntimeError("Ground route exceeds bounds or has wrong weather")
    return commands,frames[-1]

def native_log_ok(text,job,engine,commands,weather):
    if not engine.matches_build(text,job) or "LogExit: Exiting." not in text or text.count("Log file closed,")!=1:
        return False
    if commands not in text or any(x in text for x in ("Fatal error","Ensure condition failed","GENESIS_SMOKE YIELD")):
        return False
    if re.search(r"(?:LANTERN_ROUTE command=\S+ ok=0|: Error:)",text):
        return False
    for cmd in ("LanternValleys","LanternTwin","LanternResume","LanternSiteDense","LanternGround"+weather.title()):
        if text.count(f"LANTERN_ROUTE command={cmd} ok=1")!=1:return False
    actual=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',text)
    if ",".join(f"{frame}:{cmd}" for cmd,frame in actual)!=commands:return False
    return "GROUND_WITNESS_SOLE " in text

def screenshot(profile):
    folder=profile/"Saved"/"Screenshots"/"Windows"
    files=sorted(folder.glob("*.png"))
    if len(files)!=1:raise RuntimeError("Expected exactly one actual private route image")
    image=files[0]
    if image.resolve()!=image or image.is_symlink():raise RuntimeError("Unsafe screenshot")
    with image.open("rb") as stream:header=stream.read(24)
    if len(header)!=24 or header[:8]!=b"\x89PNG\r\n\x1a\n" or header[12:16]!=b"IHDR" or struct.unpack(">II",header[16:24])!=(1600,900):
        raise RuntimeError("Unexpected native screenshot dimensions")
    return {"path":str(image),"sha256":digest(image)}

def phase(job,engine,blob,weather,attempt,staged):
    from Performance.Governor.Handoff import wait_for_phase
    require_job(job,engine,staged)
    p=paths(job,engine,weather,attempt)
    if any(v.exists() for v in p.values()):raise RuntimeError("Ground qualification requires fresh evidence")
    commands,frames=route(blob,weather)
    exe=private_path(engine.SLOTS/str(job["id"])/"Windows",engine.SLOTS/str(job["id"])/"Windows"/"UnwrittenLands.exe")
    args=[exe,"-GenesisPackageSmoke","-LanternTwinSmoke","-GroundContactWitness",
          "-WaymarkTest","-BookRoute","-CoveMenuReview","-unattended","-RenderOffscreen","-SaveToUserDir",
          f"-UserDir={p['profile']}",f"-abslog={p['log']}","-NoSplash","-Windowed","-ForceRes",
          "-ResX=1600","-ResY=900","-Deterministic","-fps=24","-NoIni",f"-seconds={frames//24+12}",
          f"-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES={frames+10}","-csvExecCmds="+commands]
    # The snap clip must actually be dispatched. No -NoSound.
    env={**os.environ,"UNWRITTEN_REVIEW_ROOT":str(engine.ROOT),"UNWRITTEN_SMOKE_SIGNAL":str(p["signal"])}
    engine.player_window();engine.preflight();require_job(job,engine,staged)
    started=time.monotonic()
    code=None;overlap=False;error=None
    with p["process"].open("xb") as output:
        child=engine.start_phase(args,output,env=env)
        def renew():
            require_job(job,engine,staged);engine.preflight()
            if time.monotonic()-started>360:raise TimeoutError("Ground qualification exceeded bounded deadline")
        try:
            code,overlap=wait_for_phase(child,lambda:engine.playing(review_pid=child.pid),
                lambda:p["signal"].touch(exist_ok=False),renew)
        except Exception as exc:
            # Request cooperative exit. Never touch another game or a player lease.
            p["signal"].touch(exist_ok=True)
            try:child.wait(timeout=15)
            except subprocess.TimeoutExpired:
                if child.poll() is None:child.terminate();child.wait(timeout=10)
            error=str(exc)
    row={"weather":weather,"status":"FAIL","exit":code,"overlap":overlap,
         "duration_s":round(time.monotonic()-started,3),**{k:str(v) for k,v in p.items()},
         "arguments":[str(x) for x in args],"route":commands}
    if p["log"].is_file():row["log_sha256"]=digest(p["log"])
    if p["process"].is_file():row["process_sha256"]=digest(p["process"])
    if error:row["error"]=error
    elif code==75 or overlap:row["status"]="YIELDED"
    elif code==0 and p["log"].is_file() and native_log_ok(p["log"].read_text(errors="replace"),job,engine,commands,weather):
        try:row["capture"]=screenshot(p["profile"]);row["status"]="PASS"
        except (RuntimeError,OSError) as exc:row["error"]=str(exc)
    else:row["error"]="Exact native route, clean exit, or actual sole evidence missing"
    return row

def validate_pair(results,witness):
    if [r.get("weather") for r in results]!=list(WEATHERS) or not all(r.get("status")=="PASS" and r.get("exit")==0 and not r.get("overlap") for r in results):
        raise RuntimeError("Both clean isolated native phases required")
    for row in results:
        if digest(Path(row["log"]))!=row["log_sha256"] or digest(Path(row["process"]))!=row["process_sha256"]:
            raise RuntimeError("Native evidence changed after phase")
        if screenshot(Path(row["profile"]))!=row["capture"]:
            raise RuntimeError("Native image changed after phase")
    outputs=[witness.load(Path(r["log"])) for r in results]
    # Native witness API is version-bound; don't weaken or substitute it.
    for log in outputs:
        if not log:raise RuntimeError("No witnessed native ground events")
        for kind,rows in log.items():
            for row in rows:
                for k,v in row.items():
                    if k not in ("mesh","asset") and not math.isfinite(float(v)):
                        raise RuntimeError(f"Invalid native {kind} field {k}")
    summary=io.StringIO()
    with contextlib.redirect_stdout(summary):witness.validate(*outputs,require_scan=True)
    if not summary.getvalue().startswith("PASS packaged ground witness:"):
        raise RuntimeError("Exact witness did not issue a passing verdict")
    return {"summary":summary.getvalue().strip(),
            "event_counts":{r["weather"]:{k:len(v) for k,v in log.items()} for r,log in zip(results,outputs)},
            "rendered_route_capture":True,"visual_review_required":True}

def execute(job,engine,*,staged,manifest_check=None):
    if manifest_check is None:
        from PracticeQualification import check_manifest as manifest_check
    require_job(job,engine,staged);manifest_check(job,engine)
    blob,witness=witness_source(job)
    attempt=str(time.time_ns())
    report=engine.LOG/f"{job['id']:03}-GroundContact-{attempt}.json"
    private_path(engine.LOG,report)
    if report.exists():raise RuntimeError("Duplicate ground qualification receipt")
    result={"status":"FAIL","id":job["id"],"sha":job["sha"],
            "private_receipt_sha256":job["lantern_private"]["receipt_sha256"],"staged":staged,
            "publication_authority":False,"attempt":attempt,"witness_sha256":hashlib.sha256(blob).hexdigest(),
            "runner_sha256":digest(Path(__file__)),"results":[]}
    try:
        for weather in WEATHERS:
            require_job(job,engine,staged)
            row=phase(job,engine,blob,weather,attempt,staged)
            result["results"].append(row);engine.write(report,result)
            if row["status"]=="YIELDED":
                result["status"]="YIELDED";return result
        result["evidence"]=validate_pair(result["results"],witness)
        require_job(job,engine,staged);manifest_check(job,engine)
        result["status"]="PASS"
    except (AssertionError,OSError,ValueError,TypeError,RuntimeError,KeyError) as exc:
        result["error"]=str(exc) or type(exc).__name__
    finally:
        engine.write(report,result)
    return result

def qualify_staged(job,engine):
    """Canonical worker only, inside its already-held exclusive worker lease.
    Return a truthful receipt; no publication, queue changes, or bypass.
    """
    return execute(job,engine,staged=True)["status"]=="PASS"

def qualify_published(seq,revision,engine):
    with engine.lock("worker"):
        job=engine.load(engine.LATEST)
        if job.get("id")!=seq or job.get("sha")!=revision:raise RuntimeError("Exact published build required")
        return execute(job,engine,staged=False)

def main():
    if len(sys.argv)!=3:raise SystemExit("Usage: GroundContactQualification.py BUILD EXACT_SHA (D-focused)")
    import Package as engine
    result=qualify_published(int(sys.argv[1]),sys.argv[2],engine)
    print(json.dumps(result),flush=True)
    return 0 if result["status"]=="PASS" else 75 if result["status"]=="YIELDED" else 1

if __name__=="__main__":raise SystemExit(main())
