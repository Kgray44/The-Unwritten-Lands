"""Actual native editor-game 21-variant rooted wind witness under worker lease."""
import hashlib,json,os,re,subprocess,sys,time
from pathlib import Path
from PIL import Image
from GroundContactQualification import native_integrity,private_path,require_job,digest
from EditorFlightQualification import editor_identity
from Performance.Governor.Handoff import wait_for_phase

REPO=Path(__file__).resolve().parents[1]
WIND_TEST=REPO/"Tests/Verdant/Lantern"
sys.path.insert(0,str(WIND_TEST))
import WindSpecies,WindRendered,WindRenderedRigid,YoungAdoption

def exact_source(job):
    paths=("Tools/LanternWindQualification.py","Tests/Verdant/Lantern/WindSpecies.py",
           "Tests/Verdant/Lantern/WindRendered.py","Tests/Verdant/Lantern/WindRenderedRigid.py","Tests/Verdant/Lantern/YoungAdoption.py","Tools/Verdant/Lantern/Palette.json")
    result={}
    for p in paths:
        expected=subprocess.check_output(["git","show",job["sha"]+":"+p],cwd=REPO)
        actual=(REPO/p).read_bytes().replace(b"\r\n",b"\n")
        if actual!=expected:raise RuntimeError("Wind qualification source differs from queued revision: "+p)
        result[p]=hashlib.sha256(actual).hexdigest()
    return result

def frame_verdict(specimen,images,project):
    regions=WindRendered.native_regions(project)
    metrics={}
    for name,sequence in (("calm",images[:3]),("breeze",images[3:])):
        metrics[name]=[WindRendered.inspect(a,b,regions) for a,b in zip(sequence,sequence[1:])]
    def values(state,zone,key):
        return [p[zone][key] for p in metrics[state] if p[zone]["status"]=="MEASURED"]
    root_calm=values("calm","root","median_motion_px");root_breeze=values("breeze","root","median_motion_px")
    crown_calm=[v for k in ("crown_left","crown_right") for v in values("calm",k,"p90_motion_px")]
    crown_breeze=[v for k in ("crown_left","crown_right") for v in values("breeze",k,"p90_motion_px")]
    residual=[v for k in ("crown_left","crown_right") for v in values("breeze",k,"nonrigid_residual_p90_px")]
    status="INSUFFICIENT_TEXTURE"
    if root_calm and root_breeze and crown_calm and crown_breeze and residual:
        stable=max(root_breeze)<=max(1.,max(root_calm)+1.)
        lively=max(crown_breeze)>max(.5,max(crown_calm)+.25) and max(residual)>.5
        status="RENDERED_MOTION_OBSERVED" if stable and lively else "MOTION_NOT_QUALIFIED"
    rigid_regions=WindRenderedRigid.projected_bands(project)
    rigid_metrics={name:[WindRenderedRigid.pair(a,b,rigid_regions) for a,b in zip(sequence,sequence[1:])]
                   for name,sequence in (("calm",images[:3]),("breeze",images[3:]))}
    rigid_status=WindRenderedRigid.verdict(rigid_metrics["calm"],rigid_metrics["breeze"])
    old_status=status
    if rigid_status!="DIFFERENTIAL_CROWN_MOTION_OBSERVED":status=rigid_status
    # Preserve both the original motion check and the stronger proper rigid
    # rotation fit. Passing either alone cannot qualify animated branches.
    if old_status!="RENDERED_MOTION_OBSERVED" and status=="RENDERED_MOTION_OBSERVED":status=old_status
    return {"asset":specimen[0],"material":specimen[1],"pipeline":specimen[2],"status":status,
        "regions":regions,"metrics":metrics,"rigid_regions":rigid_regions,"rigid_metrics":rigid_metrics,"rigid_status":rigid_status,"translation_status":old_status,"frames":[{"path":str(x),"sha256":digest(x)} for x in images]}

def qualify_editor(job,engine):
    if not job.get("editor_flight_gate") or not job.get("lantern_private"):raise RuntimeError("Exact private editor candidate required")
    require_job(job,engine,True);source=exact_source(job);project,identity=editor_identity(job,engine)
    attempt=str(time.time_ns());tag=f"{job['id']:03}-EditorWind-{attempt}"
    report=engine.LOG/(tag+".json")
    proof={"status":"BLOCKED","id":job["id"],"sha":job["sha"],"identity":identity,"source":source,
           "runtime":"editor_game","publication_authority":False,"scope":"Actual fixed-camera native render and source pathway; not CPU bone transforms or owner art approval."}
    try:
        profile=private_path(engine.ROOT/"Tests",engine.ROOT/"Tests"/f"BookRoute-LanternWind-{job['id']}-{attempt}")
        log=private_path(engine.LOG,engine.LOG/(tag+".log"));process=private_path(engine.LOG,engine.LOG/(tag+".process.log"))
        signal=private_path(engine.LOG,engine.LOG/(tag+".yield"))
        if any(x.exists() for x in (profile,log,process,signal)):raise RuntimeError("Fresh private wind profile required")
        engine.player_window();engine.preflight();require_job(job,engine,True)
        profile.mkdir(parents=True)
        palette=REPO/"Tools/Verdant/Lantern/Palette.json"
        commands=WindSpecies.route(palette);frame=int(commands.split(",")[-1].split(":")[0])
        args=[engine.UE/"Engine/Binaries/Win64/UnrealEditor.exe",project,job["map"],"-game","-NoLiveCoding","-NoAutoRecompile","-NoP4","-NoRestoreOpenAssets",
              "-GenesisPackageSmoke","-LanternTwinSmoke","-WaymarkTest","-BookRoute","-CoveMenuReview","-unattended","-RenderOffscreen","-NoSound","-SaveToUserDir",
              f"-UserDir={profile}",f"-abslog={log}","-NoSplash","-Windowed","-ForceRes","-ResX=1600","-ResY=900","-Deterministic","-fps=24",
              f"-seconds={frame//24+18}",f"-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES={frame+10}","-csvExecCmds="+commands]
        env={**os.environ,"UNWRITTEN_REVIEW_ROOT":str(engine.ROOT),"UNWRITTEN_SMOKE_SIGNAL":str(signal)}
        started=time.monotonic()
        with process.open("xb") as out:
            child=engine.start_phase(args,out,env=env)
            def renew():
                engine.preflight();require_job(job,engine,True)
                if time.monotonic()-started>660:raise TimeoutError("Native all-species wind route exceeded bound")
            try:code,overlap=wait_for_phase(child,lambda:engine.playing(review_pid=child.pid),lambda:signal.touch(exist_ok=False),renew)
            except Exception:
                signal.touch(exist_ok=True)
                try:child.wait(timeout=15)
                except subprocess.TimeoutExpired:
                    if child.poll() is None:child.terminate();child.wait(timeout=10)
                raise
        proof.update(profile=str(profile),log=str(log),process=str(process),exit=code,route=commands)
        if code==75 or overlap:proof["status"]="YIELDED";return proof
        if code!=0 or not log.is_file():raise RuntimeError("Actual native wind route did not exit cleanly")
        text=log.read_text(encoding="utf-8",errors="replace")
        if not native_integrity(text,job,engine,commands):raise RuntimeError("Native exact wind route integrity failure")
        if re.search(r"Invalid material .* used on Nanite static mesh|Default Material will be used in game|missing usage flag|WILDWOOD_REGROWTH fallback|LANDSCAPE stock fallback",text):raise RuntimeError("Actual native art fallback invalidates wind witness")
        native=WindSpecies.inspect(log,palette)
        native["young_source_adoption"]=YoungAdoption.inspect(text.split("LANTERN_ROUTE command=LanternTwin ok=1",1)[1])
        # All actual Alder specimens must use the qualified derivative, not
        # only appear in source logs. Spruce must retain GPU-only provider.
        if any("/Game/BlackAlder/RuntimeWind/" not in row[1] for row in native["source_species"][:17]):
            raise RuntimeError("Actual near Alder material did not select rooted derivative")
        images=sorted((profile/"Saved"/"Screenshots").rglob("*.png"),key=lambda x:x.stat().st_mtime_ns)
        if len(images)!=126:raise RuntimeError("Expected 126 actual source-species screenshot frames")
        for img in images:
            with Image.open(img) as im:
                if im.size!=(1600,900):raise RuntimeError("Native wind screenshot dimensions differ")
        proof["native"]=native;proof["log_sha256"]=digest(log);proof["results"]=[]
        for i,row in enumerate(native["source_species"]):
            try:result=frame_verdict(row,images[i*6:i*6+6],native["projections"][2*i])
            except ValueError as exc:
                result={"asset":row[0],"status":"INSUFFICIENT_TEXTURE","reason":str(exc),
                    "frames":[{"path":str(x),"sha256":digest(x)} for x in images[i*6:i*6+6]]}
            proof["results"].append(result);engine.write(report,proof)
        if editor_identity(job,engine)!=(project,identity):raise RuntimeError("Native editor identity changed")
        proof["status"]="PASS" if all(row["status"]=="RENDERED_MOTION_OBSERVED" for row in proof["results"]) else "FAIL"
        proof["visual_review_required"]=True
        return proof
    except (OSError,RuntimeError,ValueError,AssertionError,KeyError,TimeoutError) as exc:
        proof["error"]=str(exc);return proof
    finally:engine.write(report,proof)
