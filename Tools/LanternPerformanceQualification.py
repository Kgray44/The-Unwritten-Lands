"""Exact-package screenshot-free uncapped Lantern performance qualification.

Read-only published-build or explicitly authorized current-stage diagnostics.
No publication authority, no user save mutations, player-priority lease.
"""
from __future__ import annotations
import hashlib,json,math,os,re,subprocess,sys,time,types
from pathlib import Path
from GroundContactQualification import digest,private_path,require_job

REPO=Path(__file__).resolve().parents[1]
PROFILE="Tests/Verdant/Lantern/Profile.py"
FRAME_AUDIT="Tools/FrameAudit.py"
EDITIONS=("control","twin")
WIDTH,HEIGHT=1280,720

def exact_source(job,repo=REPO):
    if not __debug__:raise RuntimeError("Profile assertions must be enabled")
    source=lambda name:subprocess.check_output(["git","show",job["sha"]+":"+name],cwd=repo)
    blob,audit=source(PROFILE),source(FRAME_AUDIT)
    if (repo/FRAME_AUDIT).read_bytes()!=audit:raise RuntimeError("FrameAudit differs from exact native game revision")
    module=types.ModuleType("exact_lantern_profile")
    module.__file__=str(repo/PROFILE)
    exec(compile(blob,module.__file__,"exec"),module.__dict__)
    return module,hashlib.sha256(blob).hexdigest(),hashlib.sha256(audit).hexdigest()

def paths(job,engine,edition,attempt,pass_name="initial"):
    if pass_name not in ("initial","warm") or edition not in EDITIONS or not re.fullmatch(r"[0-9]{10,24}",attempt):raise ValueError("Invalid profile attempt")
    tag=f"{job['id']:03}-LanternUncapped-{pass_name}-{edition}-{attempt}"
    return {"profile":private_path(engine.ROOT/"Tests",engine.ROOT/"Tests"/("BookRoute-"+tag)),
            **{name:private_path(engine.LOG,engine.LOG/(tag+suffix)) for name,suffix in
               (("log",".log"),("process",".process.log"),("signal",".yield"))}}

def arguments(job,engine,p,profile,edition):
    commands=profile.uncapped_route(edition=="twin")
    last=max(int(x.split(":",1)[0]) for x in commands.split(","))
    # UE5.9 FCsvProfiler::EndFrame requests clean exit only after capture
    # finalization when -ExitAfterCsvProfiling is present. Do not put Quit
    # after capture frames: UE CSV frame-exec commands are capture-only.
    capture_frames=last+340
    exe=private_path(engine.SLOTS/str(job["id"])/"Windows",engine.SLOTS/str(job["id"])/"Windows"/"UnwrittenLands.exe")
    return [exe,"-unattended","-RenderOffscreen","-NoSound","-BookRoute","-CoveMenuReview","-WaymarkTest","-SaveToUserDir",
            "-LanternTwinSmoke","-WildsAudit","-ReachAudit","-ReachVerify","-GenesisPackageSmoke",
            f"-UserDir={p['profile']}",f"-abslog={p['log']}","-Windowed","-ForceRes",f"-ResX={WIDTH}",f"-ResY={HEIGHT}",
            "-NoIni","-csvGpuStats","-csvCategories=GPUMem","-ExitAfterCsvProfiling","-seconds=480",
            f"-ExecCmds=t.MaxFPS 0,r.VSync 0,csv.Benchmark 0,csv.ForceExit 0,CsvProfile FRAMES={capture_frames}",
            "-csvExecCmds="+commands],capture_frames

def csv_evidence(profile_path):
    directory=profile_path/"Saved"/"Profiling"/"CSV"
    if not directory.is_dir() or not directory.resolve().is_relative_to(profile_path.resolve()):
        raise RuntimeError("Native CSV output directory missing or escaped private profile")
    files=sorted(directory.glob("*.csv"))
    if len(files)!=1:raise RuntimeError("Expected exactly one native CSV capture")
    path=private_path(directory,files[0])
    if path.stat().st_size<128:raise RuntimeError("Native CSV is incomplete")
    if list((profile_path/"Saved"/"Screenshots").rglob("*.png")):
        raise RuntimeError("Screenshot work contaminated uncapped profiling")
    return {"csv":str(path),"csv_sha256":digest(path)}

def site_rows(text,edition,names):
    expected=int(edition=="twin")
    rows=[]
    for n,t,x,c,f in re.findall(r"LANTERN_SITE name=(\w+) twin=([01]) xyz=([-.,\d]+) camera=([-.,\d]+) FOV=([.\d]+)",text):
        if int(t)!=expected:raise ValueError("Wrong edition native site")
        pos=tuple(map(float,x.split(","))); camera=tuple(map(float,c.split(",")));fov=float(f)
        if len(pos)!=3 or len(camera)!=2 or any(not math.isfinite(v) for v in (*pos,*camera,fov)):
            raise ValueError("Invalid native camera evidence")
        rows.append((n,pos,camera,fov))
    if tuple(r[0] for r in rows)!=tuple(names):raise ValueError("Missing/reordered actual native sites")
    return rows

def paired_views(a,b):
    if len(a)!=12 or len(b)!=12:raise ValueError("Twelve paired native views required")
    for (n,p,c,f),(m,q,d,g) in zip(a,b):
        tolerance=5. if n in ("Spawn","Ground") else .01
        if n!=m or c!=d or f!=g or max(abs(x-y) for x,y in zip(p,q))>=tolerance:
            raise ValueError(f"Mismatched native camera or position at {n}")
    return True

def pso_lower_bound(text):
    rows=re.findall(r"LogPSOHitching: Encountered (\d+) PSO creation hitches so far \((\d+) graphics, (\d+) compute\)\. (\d+) of them were precached\.",text)
    if not rows:return None # Do not infer zero hitches from no threshold message.
    total,graphics,compute,precached=map(int,max(rows,key=lambda r:int(r[0])))
    return {"reported_hitches_at_least":total,"graphics":graphics,"compute":compute,"precached":precached}

def phase(job,engine,profile,edition,attempt,staged,pass_name="initial"):
    from Performance.Governor.Handoff import wait_for_phase
    require_job(job,engine,staged)
    p=paths(job,engine,edition,attempt,pass_name)
    if any(x.exists() for x in p.values()):raise RuntimeError("Profile requires fresh isolated evidence")
    args,capture_frames=arguments(job,engine,p,profile,edition)
    env={**os.environ,"UNWRITTEN_REVIEW_ROOT":str(engine.ROOT),"UNWRITTEN_SMOKE_SIGNAL":str(p["signal"])}
    engine.player_window();engine.preflight();require_job(job,engine,staged)
    started=time.monotonic();code=None;overlap=False;error=None
    with p["process"].open("xb") as output:
        child=engine.start_phase(args,output,env=env)
        def renew():
            require_job(job,engine,staged);engine.preflight()
            if time.monotonic()-started>510:raise TimeoutError("Uncapped performance profile exceeded bounded deadline")
        try:
            code,overlap=wait_for_phase(child,lambda:engine.playing(review_pid=child.pid),
                lambda:p["signal"].touch(exist_ok=False),renew)
        except Exception as exc:
            p["signal"].touch(exist_ok=True)
            try:child.wait(timeout=15)
            except subprocess.TimeoutExpired:
                if child.poll() is None:child.terminate();child.wait(timeout=10)
            error=str(exc)
    result={"edition":edition,"pass":pass_name,"status":"FAIL","exit":code,"overlap":overlap,
            "capture_frames":capture_frames,"duration_s":round(time.monotonic()-started,3),
            **{k:str(v) for k,v in p.items()},"arguments":[str(v) for v in args]}
    if p["log"].is_file():result["log_sha256"]=digest(p["log"])
    if p["process"].is_file():result["process_sha256"]=digest(p["process"])
    if error:result["error"]=error
    elif code==75 or overlap:result["status"]="YIELDED"
    elif code==0 and p["log"].is_file():
        try:
            text=p["log"].read_text(errors="replace")
            if not engine.matches_build(text,job) or text.count("Log file closed,")!=1:
                raise RuntimeError("Exact native build identity or clean exit missing")
            profile.verify_uncapped_log(p["log"])
            result["sites"]=site_rows(text,edition,profile.SITES)
            result["pso_hitches_lower_bound"]=pso_lower_bound(text)
            result.update(csv_evidence(p["profile"]))
            result["status"]="PASS"
        except (RuntimeError,ValueError,OSError) as exc:result["error"]=str(exc)
    else:result["error"]="Native capture failed or exited unverified"
    return result

def validate_pair(rows,profile):
    if [r.get("edition") for r in rows]!=list(EDITIONS) or not all(r.get("status")=="PASS" and r.get("exit")==0 and not r.get("overlap") for r in rows):
        raise RuntimeError("Both clean isolated uncapped native phases required")
    for row in rows:
        for key in ("log","process","csv"):
            if digest(Path(row[key]))!=row[key+"_sha256"]:raise RuntimeError("Native evidence changed")
        if csv_evidence(Path(row["profile"]))!={k:row[k] for k in ("csv","csv_sha256")}:
            raise RuntimeError("Native capture changed")
    paired_views(rows[0]["sites"],rows[1]["sites"])
    report=profile.compare(Path(rows[0]["csv"]),Path(rows[1]["csv"]),uncapped_logs=[Path(r["log"]) for r in rows])
    for key in EDITIONS:
        frames=report[key]["aggregate_uncapped_frames"]
        if not frames or frames.get("samples")!=180*12 or not all(math.isfinite(frames[v]) and frames[v]>0 for v in ("mean_fps","one_percent_low_fps")):
            raise RuntimeError("Missing aggregate actual uncapped frame measurements")
    return report

def execute(job,engine,*,staged=False,manifest_check=None):
    if manifest_check is None:
        from PracticeQualification import check_manifest as manifest_check
    require_job(job,engine,staged);manifest_check(job,engine)
    profile,profile_hash,frame_hash=exact_source(job)
    attempt=str(time.time_ns())
    output=private_path(engine.LOG,engine.LOG/f"{job['id']:03}-LanternUncapped-{attempt}.json")
    if output.exists():raise RuntimeError("Duplicate private performance receipt")
    receipt={"status":"FAIL","id":job["id"],"sha":job["sha"],"private_receipt_sha256":job["lantern_private"]["receipt_sha256"],
             "publication_authority":False,"source_profile_sha256":profile_hash,"source_frame_audit_sha256":frame_hash,
             "runner_sha256":digest(Path(__file__)),"resolution":[WIDTH,HEIGHT],"audio":"disabled identically","results":[]}
    try:
        # Driver/PSO caches are not wiped (the user relies on them). Control
        # and twin each warm once, then repeat in the opposite order to
        # separate initial admission effects from already visited views.
        pairs={}
        for pass_name,editions in (("initial",EDITIONS),("warm",tuple(reversed(EDITIONS)))):
            phase_rows=[]
            for edition in editions:
                require_job(job,engine,staged);manifest_check(job,engine)
                result=phase(job,engine,profile,edition,attempt,staged,pass_name)
                receipt["results"].append(result);phase_rows.append(result);engine.write(output,receipt)
                if result["status"]!="PASS":
                    receipt["status"]=result["status"];return receipt
            ordered=sorted(phase_rows,key=lambda row:EDITIONS.index(row["edition"]))
            pairs[pass_name]=validate_pair(ordered,profile)
        receipt["performance"]={**pairs,"cache_policy":"No shader/driver cache deletion; initial control/twin then warm twin/control. Initial is not proven cold-cache."}
        receipt["status"]="PASS"
    except (RuntimeError,ValueError,OSError,subprocess.SubprocessError) as exc:
        receipt["error"]=str(exc)
    finally:engine.write(output,receipt)
    return receipt

def qualify_published(seq,revision,engine):
    with engine.lock("worker"):
        job=engine.load(engine.LATEST)
        if job.get("id")!=seq or job.get("sha")!=revision:raise RuntimeError("Exact published build required")
        return execute(job,engine)

def main():
    if len(sys.argv)!=3:raise SystemExit("Usage: LanternPerformanceQualification.py BUILD EXACT_SHA (D-focused)")
    import Package as engine
    receipt=qualify_published(int(sys.argv[1]),sys.argv[2],engine)
    print(json.dumps(receipt));return 0 if receipt["status"]=="PASS" else 75 if receipt["status"]=="YIELDED" else 1
if __name__=="__main__":raise SystemExit(main())
