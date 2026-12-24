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
EDITOR_PHASES=("inventory",*WEATHERS)
REPO=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(REPO/"Tests/Verdant/Lantern"))
import YoungAdoption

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
    if weather not in EDITOR_PHASES or not re.fullmatch(r"[0-9]{10,24}",attempt):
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

def route(blob,weather,*,inventory_only=False):
    if weather not in WEATHERS:raise ValueError("Unsupported weather")
    args=[sys.executable,"-B","-","--route","--edition","twin","--weather",weather]
    if inventory_only:args.append("--inventory-only")
    commands=subprocess.check_output(args,input=blob).decode().strip()
    actions=commands.split(",")
    if not actions or any(not re.fullmatch(r"\d+:(?:Genesis\.BookRoute Lantern\w+|Input\.[+-]key [WASD]|Shot)",x) for x in actions):
        raise RuntimeError("Unexpected exact-revision route instruction")
    frames=[int(x.split(":",1)[0]) for x in actions]
    required="LanternGroundInventory" if inventory_only else "LanternGround"+weather.title()
    if frames!=sorted(set(frames)) or frames[-1]>(1200 if inventory_only else 6000) or not any(x.endswith(required) for x in actions):
        raise RuntimeError("Ground route exceeds bounds or has wrong weather")
    return commands,frames[-1]

def native_integrity(text,job,engine,commands):
    if not engine.matches_build(text,job) or "LogExit: Exiting." not in text or text.count("Log file closed,")!=1:
        return False
    if commands not in text or any(x in text for x in ("Fatal error","Ensure condition failed","GENESIS_SMOKE YIELD")):
        return False
    if re.search(r": Error:",text):return False
    actual=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',text)
    return ",".join(f"{frame}:{cmd}" for cmd,frame in actual)==commands

def inventory_evidence(text,*,aspen_trial=False):
    if "LANTERN_ROUTE command=LanternTwin ok=1" not in text:return None
    trial=text.split("LANTERN_ROUTE command=LanternTwin ok=1",1)[1]
    if any(x in trial for x in ("WILDWOOD_REGROWTH fallback=prior","LANDSCAPE stock fallback","LANTERN_UNDERWOOD_REJECT","LANTERN_VALE_REJECT")):return None
    if "WOODLAND_REVEAL " not in trial:return None
    try:young=YoungAdoption.inspect(trial,aspen_trial=aspen_trial)
    except AssertionError:return None
    rows=re.findall(r"GROUND_WITNESS_INVENTORY codes=(\d+) live=(\d+) leaves=(\d+) stock_twigs=(\d+)",trial)
    if len(rows)!=1:return None
    mask,live,leaves,twigs=map(int,rows[0])
    counts={}
    for line in re.findall(r"GROUND_WITNESS_GROUP ([^\r\n]+)",trial):
        r=dict(re.findall(r"(\w+)=([^\s]+)",line))
        try:
            code,count=int(r["code"]),int(r["count"])
            ready=tuple(int(r[k]) for k in ("registered","visible","hidden","async","tree","collision"))==(1,1,0,0,1,0)
            if ready and 401<=code<=410 and count>0 and r["mesh"]!="none":
                counts[code]=counts.get(code,0)+count
        except (KeyError,ValueError):return None
    if mask!=1023 or set(counts)!=set(range(401,411)) or live!=sum(counts.values()) or leaves!=sum(counts[k] for k in range(401,407)) or not 0<twigs<=counts[407]+counts[408]:
        return None
    return {"mask":mask,"live":live,"leaves":leaves,"stock_twigs":twigs,"counts":{str(k):v for k,v in counts.items()},"young_source_adoption":young}

def native_log_ok(text,job,engine,commands,weather,*,inventory_only=False):
    if not native_integrity(text,job,engine,commands):return False
    if re.search(r"LANTERN_ROUTE command=\S+ ok=0",text):return False
    required=("LanternValleys","LanternTwin","LanternResume")
    required+=("LanternGroundInventory",) if inventory_only else ("LanternSiteDense","LanternGround"+weather.title())
    for cmd in required:
        if text.count(f"LANTERN_ROUTE command={cmd} ok=1")!=1:return False
    if inventory_only:return inventory_evidence(text,aspen_trial=bool((job.get("lantern_private") or {}).get("aspen_trial"))) is not None
    try:YoungAdoption.inspect(text.split("LANTERN_ROUTE command=LanternTwin ok=1",1)[1],aspen_trial=bool((job.get("lantern_private") or {}).get("aspen_trial")))
    except AssertionError:return False
    if "LanternGroundInventory" in commands and inventory_evidence(text,aspen_trial=bool((job.get("lantern_private") or {}).get("aspen_trial"))) is None:return False
    return "GROUND_WITNESS_SOLE " in text
def screenshot(profile,*,editor=False):
    folder=profile/"Saved"/"Screenshots"
    platforms=("WindowsEditor","Windows") if editor else ("Windows",)
    files=sorted(file for platform in platforms for file in (folder/platform).glob("*.png"))
    if len(files)!=1:raise RuntimeError("Expected exactly one actual private route image")
    image=files[0]
    if image.resolve()!=image or image.is_symlink():raise RuntimeError("Unsafe screenshot")
    with image.open("rb") as stream:header=stream.read(24)
    if len(header)!=24 or header[:8]!=b"\x89PNG\r\n\x1a\n" or header[12:16]!=b"IHDR" or struct.unpack(">II",header[16:24])!=(1600,900):
        raise RuntimeError("Unexpected native screenshot dimensions")
    return {"path":str(image),"sha256":digest(image)}

def phase(job,engine,blob,weather,attempt,staged,*,editor_project=None,inventory_only=False):
    from Performance.Governor.Handoff import wait_for_phase
    require_job(job,engine,staged)
    young=REPO/"Tests/Verdant/Lantern/YoungAdoption.py"
    expected_young=subprocess.check_output(["git","show",job["sha"]+":Tests/Verdant/Lantern/YoungAdoption.py"],cwd=REPO)
    if young.read_bytes().replace(b"\r\n",b"\n")!=expected_young:raise RuntimeError("Native young identity comparator differs from exact queued source")
    p=paths(job,engine,"inventory" if inventory_only else weather,attempt)
    if any(v.exists() for v in p.values()):raise RuntimeError("Ground qualification requires fresh evidence")
    commands,frames=route(blob,weather,inventory_only=inventory_only)
    if editor_project is not None:
        if not staged or editor_project!=engine.SRC/"UnwrittenLands.uproject":raise RuntimeError("Exact staged editor project required")
        launch=[engine.UE/"Engine/Binaries/Win64/UnrealEditor.exe",editor_project,"/Game/UnwrittenLands/Worlds/Maps/L_Windward","-game","-NoLiveCoding","-NoP4","-NoRestoreOpenAssets","-NoAutoRecompile"]
    else:launch=[private_path(engine.SLOTS/str(job["id"])/"Windows",engine.SLOTS/str(job["id"])/"Windows"/"UnwrittenLands.exe")]
    args=[*launch,*(["-LanternAspenTrial"] if (job.get("lantern_private") or {}).get("aspen_trial") else []),*(["-LanternQualifiedWindPreview"] if job.get("owner_v7_roster_preview") else []),"-GenesisPackageSmoke","-LanternTwinSmoke","-GroundContactWitness",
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
    row={"weather":"inventory" if inventory_only else weather,"status":"BLOCKED","runtime":"editor_game" if editor_project is not None else "package","exit":code,"overlap":overlap,
         "duration_s":round(time.monotonic()-started,3),**{k:str(v) for k,v in p.items()},
         "arguments":[str(x) for x in args],"route":commands}
    if p["log"].is_file():row["log_sha256"]=digest(p["log"])
    if p["process"].is_file():row["process_sha256"]=digest(p["process"])
    if error:row["error"]=error
    elif code==75 or overlap:row["status"]="YIELDED"
    elif code in (0,1) and p["log"].is_file():
        text=p["log"].read_text(errors="replace")
        if native_integrity(text,job,engine,commands):
            if code==0 and native_log_ok(text,job,engine,commands,weather,inventory_only=inventory_only):
                try:
                    row["capture"]=screenshot(p["profile"],editor=True) if editor_project is not None else screenshot(p["profile"])
                    if inventory_only:row["inventory"]=inventory_evidence(text,aspen_trial=bool((job.get("lantern_private") or {}).get("aspen_trial")))
                    row["status"]="PASS"
                except (RuntimeError,OSError) as exc:row["error"]=str(exc)
            else:
                row["status"]="FAIL";row["error"]="Exact completed native route failed its actual inventory/contact requirements"
        else:row["error"]="Ambiguous or incomplete exact native route"
    else:row["error"]="Native execution or exact log missing"
    return row

def validate_pair(results,witness):
    if [r.get("weather") for r in results]!=list(WEATHERS) or not all(r.get("status")=="PASS" and r.get("exit")==0 and not r.get("overlap") for r in results):
        raise RuntimeError("Both clean isolated native phases required")
    for row in results:
        if digest(Path(row["log"]))!=row["log_sha256"] or digest(Path(row["process"]))!=row["process_sha256"]:
            raise RuntimeError("Native evidence changed after phase")
        capture=screenshot(Path(row["profile"]),editor=True) if row.get("runtime")=="editor_game" else screenshot(Path(row["profile"]))
        if capture!=row["capture"]:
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
            if row["status"] in ("YIELDED","BLOCKED"):
                result["status"]=row["status"];return result
        result["evidence"]=validate_pair(result["results"],witness)
        require_job(job,engine,staged);manifest_check(job,engine)
        result["status"]="PASS"
    except (AssertionError,OSError,ValueError,TypeError,RuntimeError,KeyError) as exc:
        result["error"]=str(exc) or type(exc).__name__
    finally:
        engine.write(report,result)
    return result


def editor_source_attestation(job):
    path=Path(__file__).resolve()
    exact=subprocess.check_output(["git","show",job["sha"]+":Tools/GroundContactQualification.py"],cwd=REPO)
    if path.read_bytes().replace(b"\r\n",b"\n")!=exact:
        raise RuntimeError("Ground qualification runner differs from exact queued source")
    return hashlib.sha256(exact).hexdigest()

def editor_row_attested(row,job,engine,blob,attempt):
    """Re-read exact native log and process evidence; never trust labels."""
    try:
        weather=row["weather"]
        if row["runtime"]!="editor_game" or row["overlap"] or row["exit"] not in (0,1):return False
        p=paths(job,engine,weather,attempt)
        if any(Path(row[k])!=path for k,path in p.items()):return False
        if digest(p["log"])!=row["log_sha256"] or digest(p["process"])!=row["process_sha256"]:return False
        command,_=route(blob,"dry" if weather=="inventory" else weather,inventory_only=weather=="inventory")
        if row["route"]!=command:return False
        text=p["log"].read_text(errors="replace")
        if not native_integrity(text,job,engine,command):return False
        ok=native_log_ok(text,job,engine,command,"dry" if weather=="inventory" else weather,inventory_only=weather=="inventory")
        if row["status"]=="PASS":
            return (row["exit"]==0 and ok and screenshot(p["profile"],editor=True)==row["capture"] and
                     (weather!="inventory" or inventory_evidence(text,aspen_trial=bool((job.get("lantern_private") or {}).get("aspen_trial")))==row["inventory"]))
        return row["status"]=="FAIL" and not ok
    except (KeyError,TypeError,ValueError,RuntimeError,OSError):return False

def editor_proof_passed(job,proof,identity,engine,blob,witness):
    try:
        if (proof["status"]!="PASS" or proof["runtime"]!="editor_game" or proof["id"]!=job["id"] or
            proof["sha"]!=job["sha"] or proof["identity"]!=identity or proof["private_receipt_sha256"]!=job["lantern_private"]["receipt_sha256"] or
            proof["witness_sha256"]!=hashlib.sha256(blob).hexdigest() or proof["runner_sha256"]!=digest(Path(__file__))):
            return False
        rows=proof["results"]
        if [r["weather"] for r in rows]!=list(EDITOR_PHASES) or not all(r["status"]=="PASS" and editor_row_attested(r,job,engine,blob,proof["attempt"]) for r in rows):return False
        return validate_pair(rows[1:],witness)==proof["evidence"]
    except (AssertionError,KeyError,TypeError,ValueError,RuntimeError,OSError):return False

def editor_failure_attested(job,proof,identity,engine,blob,witness):
    try:
        if (proof["status"]!="FAIL" or proof["runtime"]!="editor_game" or proof["id"]!=job["id"] or not proof["results"] or
            proof["sha"]!=job["sha"] or proof["identity"]!=identity or proof["private_receipt_sha256"]!=job["lantern_private"]["receipt_sha256"] or
            proof["witness_sha256"]!=hashlib.sha256(blob).hexdigest() or proof["runner_sha256"]!=digest(Path(__file__))):
            return False
        rows=proof["results"]
        if [r["weather"] for r in rows]!=list(EDITOR_PHASES[:len(rows)]) or not all(editor_row_attested(r,job,engine,blob,proof["attempt"]) for r in rows):return False
        if proof.get("failure_kind")=="native_phase_failure":return rows[-1]["status"]=="FAIL" and all(r["status"]=="PASS" for r in rows[:-1])
        if proof.get("failure_kind")=="paired_contact_assertion" and len(rows)==3 and all(r["status"]=="PASS" for r in rows):
            try:validate_pair(rows[1:],witness)
            except AssertionError:return True
        return False
    except (KeyError,TypeError,ValueError,RuntimeError,OSError):return False

def qualify_editor(job,engine):
    """Canonical worker-only pre-UAT gate. Caller retains worker lock.
    Uppercase PASS/FAIL/YIELDED/BLOCKED; only PASS permits further processing.
    A real exact terminal native FAIL is separately attested for safe retirement.
    """
    seq=job["id"];gate=private_path(engine.LOG,engine.LOG/f"{seq:03}-editor-ground-gate.json")
    attempt=str(time.time_ns())
    report=private_path(engine.LOG,engine.LOG/f"{seq:03}-EditorGround-{attempt}.json")
    proof={"status":"BLOCKED","runtime":"editor_game","id":seq,"sha":job["sha"],"attempt":attempt,
           "private_receipt_sha256":job.get("lantern_private",{}).get("receipt_sha256"),
           "publication_authority":False,"runner_sha256":digest(Path(__file__)),"results":[]}
    try:
        from EditorFlightQualification import editor_identity
        if job.get("editor_ground_gate") is not True:raise RuntimeError("Explicit pre-cook ground gate required")
        require_job(job,engine,True)
        prior=engine.load(gate) if gate.exists() else {}
        project,identity=editor_identity(job,engine,prior.get("status")=="PASS")
        proof["identity"]=identity
        proof["runner_source_sha256"]=editor_source_attestation(job)
        blob,witness=witness_source(job);proof["witness_sha256"]=hashlib.sha256(blob).hexdigest()
        if prior:
            if editor_proof_passed(job,prior,identity,engine,blob,witness):return prior
            if editor_failure_attested(job,prior,identity,engine,blob,witness):return prior
            if prior.get("status")!="YIELDED" or (prior.get("id"),prior.get("sha"),prior.get("identity"))!=(seq,job["sha"],identity):
                raise RuntimeError("Existing editor ground gate is not a matching yielded or terminal exact receipt")
        for name in EDITOR_PHASES:
            engine.player_window();engine.preflight();require_job(job,engine,True)
            checked_project,checked_identity=editor_identity(job,engine)
            if (checked_project,checked_identity)!=(project,identity):raise RuntimeError("Editor DLL or source stamp changed before phase")
            row=phase(job,engine,blob,"dry" if name=="inventory" else name,attempt,True,
                      editor_project=project,inventory_only=name=="inventory")
            proof["results"].append(row);engine.write(report,proof)
            if row["status"]=="YIELDED":
                proof["status"]="YIELDED";break
            if row["status"]!="PASS":
                if row["status"]=="FAIL" and editor_row_attested(row,job,engine,blob,attempt):
                    proof["status"]="FAIL";proof["failure_kind"]="native_phase_failure"
                else:proof["status"]="BLOCKED"
                break
        else:
            try:proof["evidence"]=validate_pair(proof["results"][1:],witness)
            except AssertionError as exc:
                proof["status"]="FAIL";proof["failure_kind"]="paired_contact_assertion";proof["error"]=str(exc) or "Actual native contact witness failed"
            else:proof["status"]="PASS"
        if proof["status"] in ("PASS","FAIL"):
            _,after=editor_identity(job,engine)
            if after!=identity:raise RuntimeError("Editor identity changed during native gate")
            if proof["status"]=="PASS" and not editor_proof_passed(job,proof,identity,engine,blob,witness):raise RuntimeError("Invalid passing editor ground receipt")
            if proof["status"]=="FAIL" and not editor_failure_attested(job,proof,identity,engine,blob,witness):raise RuntimeError("Unattested native failure")
    except (AssertionError,OSError,ValueError,TypeError,RuntimeError,KeyError) as exc:
        proof["status"]="BLOCKED";proof["error"]=str(exc) or type(exc).__name__
    engine.write(report,proof);engine.write(gate,proof)
    return proof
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
