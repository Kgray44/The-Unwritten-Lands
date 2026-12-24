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
import WindSpecies,WindRendered,WindRenderedRigid,YoungAdoption,AspenTrialWind,WindPyramid,ResidualYoungWind,Compare

def exact_source(job):
    paths=("Tools/LanternWindQualification.py","Tests/Verdant/Lantern/WindSpecies.py",
           "Tests/Verdant/Lantern/AspenTrialWind.py","Tests/Verdant/Lantern/Compare.py","Tests/Verdant/Lantern/ResidualYoungWind.py","Tests/Verdant/Lantern/WindPyramid.py","Tests/Verdant/Lantern/WindRendered.py","Tests/Verdant/Lantern/WindRenderedRigid.py","Tests/Verdant/Lantern/YoungAdoption.py","Tools/Verdant/Lantern/Palette.json")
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

def verified_frames(row,images,project,bounds,*,trial=False):
    if not trial:
        return frame_verdict(row,images,project)
    regions=WindRenderedRigid.projected_bands(project)
    metrics={name:[WindPyramid.pair(a,b,regions) for a,b in zip(seq,seq[1:])]
             for name,seq in (("calm",images[:3]),("breeze",images[3:]))}
    status=WindRenderedRigid.verdict(metrics["calm"],metrics["breeze"])
    if bounds["blocked"]:status="VISUAL_OCCLUSION_UNRESOLVED"
    return {"asset":row[0],"pipeline":row[2],"status":"RENDERED_MOTION_OBSERVED" if status=="DIFFERENTIAL_CROWN_MOTION_OBSERVED" else status,
            "visual_bounds":bounds,"rigid_metrics":metrics,"frames":[{"path":str(x),"sha256":digest(x)} for x in images]}

def qualify_residual(job,engine,project,identity,roster,*,qualified_roster=False):
    # Separate real native session. The first eight-skeletal witness must
    # never stand in for these independently retained static young plants.
    commands=ResidualYoungWind.commands(roster)
    if commands is None:return {"status":"NO_RETAINED_STATIC_YOUNG","promotion_authority":False}
    if not job["lantern_private"].get("alder_wind_bounded"):
        return {"status":"BLOCKED","reason":"Exact bounded source V2 Alder receipt required"}
    require_job(job,engine,True);engine.player_window();engine.preflight()
    attempt=str(time.time_ns());tag=f"{job['id']:03}-EditorResidualWind-{attempt}"
    report=engine.LOG/(tag+".json")
    profile=private_path(engine.ROOT/"Tests",engine.ROOT/"Tests"/f"BookRoute-LanternResidualWind-{job['id']}-{attempt}")
    log=private_path(engine.LOG,engine.LOG/(tag+".log"));process=private_path(engine.LOG,engine.LOG/(tag+".process.log"))
    signal=private_path(engine.LOG,engine.LOG/(tag+".yield"))
    if any(x.exists() for x in (profile,log,process,signal)):raise RuntimeError("Fresh residual native route required")
    profile.mkdir(parents=True);frame=int(commands.split(",")[-1].split(":")[0])
    args=[engine.UE/"Engine/Binaries/Win64/UnrealEditor.exe",project,job["map"],"-game","-NoLiveCoding","-NoAutoRecompile","-NoP4","-NoRestoreOpenAssets",
          "-GenesisPackageSmoke","-LanternTwinSmoke","-LanternAspenTrial","-WaymarkTest","-BookRoute","-CoveMenuReview","-unattended","-RenderOffscreen","-NoSound","-SaveToUserDir",
          f"-UserDir={profile}",f"-abslog={log}","-NoSplash","-Windowed","-ForceRes","-ResX=1600","-ResY=900","-Deterministic","-fps=24",
          f"-seconds={frame//24+18}",f"-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES={frame+10}","-csvExecCmds="+commands]
    if qualified_roster:args.append("-LanternQualifiedWindTrial")
    env={**os.environ,"UNWRITTEN_REVIEW_ROOT":str(engine.ROOT),"UNWRITTEN_SMOKE_SIGNAL":str(signal)}
    started=time.monotonic()
    with process.open("xb") as out:
        child=engine.start_phase(args,out,env=env)
        def renew():
            engine.preflight();require_job(job,engine,True)
            if time.monotonic()-started>660:raise TimeoutError("Native residual wind route exceeded bound")
        try:code,overlap=wait_for_phase(child,lambda:engine.playing(review_pid=child.pid),lambda:signal.touch(exist_ok=False),renew)
        except Exception:
            signal.touch(exist_ok=True)
            try:child.wait(timeout=15)
            except subprocess.TimeoutExpired:
                if child.poll() is None:child.terminate();child.wait(timeout=10)
            raise
    result={"status":"BLOCKED","id":job["id"],"sha":job["sha"],"identity":identity,"profile":str(profile),"log":str(log),"route":commands,"exit":code}
    try:
        if code==75 or overlap:result["status"]="YIELDED";return result
        text=log.read_text(errors="replace")
        if code!=0 or not native_integrity(text,job,engine,commands):raise RuntimeError("Native residual exact identity/exit failed")
        result["log_sha256"]=digest(log)
        result["wind_solver_trial"]=trial_solver_evidence(text)
        rejected=re.search(r"LANTERN_VALIDATE_REJECT[^\r\n]*|GENESIS_NOTICE No safe landing[^\r\n]*|LANTERN_ROUTE command=\S+ ok=0",text)
        if rejected:result.update(status="FAIL",error="Actual residual route rejected: "+rejected.group(0));return result
        if re.search(r"Invalid material .* used on Nanite static mesh|Default Material will be used in game|missing usage flag|WILDWOOD_REGROWTH fallback|LANDSCAPE stock fallback",text):raise RuntimeError("Actual native art fallback invalidates residual witness")
        imgs=sorted((profile/"Saved"/"Screenshots").rglob("*.png"),key=lambda x:x.stat().st_mtime_ns)
        result.update(ResidualYoungWind.qualify(log,imgs,roster))
        result["log_sha256"]=digest(log)
        if any(r["checked"]!=7 for r in result.get("native",{}).get("visual_bounds",[])):
            raise RuntimeError("Current meadow-aware seven-ray residual camera evidence required")
        if editor_identity(job,engine)!=(project,identity):raise RuntimeError("Native residual editor identity changed")
        return result
    except (OSError,RuntimeError,AssertionError,ValueError,KeyError) as exc:
        result["error"]=str(exc);result["status"]="BLOCKED";return result
    finally:engine.write(report,result)

def entry_route():
    return ",".join(("205:Genesis.BookRoute LanternValleys","410:Genesis.BookRoute LanternTwin","528:Genesis.BookRoute LanternResume",
        "1100:Genesis.BookRoute LanternSiteSpawn","1200:Genesis.BookRoute LanternOpen","1240:Genesis.BookRoute LanternReturn","1280:Genesis.BookRoute LanternLeave"))

def entry_evidence(text):
    # This is a clean separately observed real entry, not a probe that
    # accepts the button click as completed travel or proves wind pixels.
    bad=re.search(r"LANTERN_VALIDATE_REJECT[^\r\n]*|GENESIS_NOTICE No safe landing[^\r\n]*|LANTERN_ROUTE command=\S+ ok=0|LANTERN_GAP |WILDWOOD_REGROWTH fallback|LANDSCAPE stock fallback|Invalid material .* used on Nanite static mesh|Default Material will be used in game|missing usage flag",text)
    if bad:raise AssertionError("Actual native comparison entry rejected: "+bad.group(0))
    assert "LANTERN_VALIDATE PASS aspen_trial=1" in text and "LANTERN_ASPEN_TRIAL explicit=1 native_meshes=4" in text,"Actual private source admission missing"
    for command in ("LanternTwin","LanternResume","LanternSiteSpawn","LanternOpen","LanternReturn","LanternLeave"):
        assert text.count("LANTERN_ROUTE command="+command+" ok=1")==1,"Missing real native route "+command
    visit=text.split("LANTERN_ROUTE command=LanternTwin ok=1",1)[1]
    assert re.search(r"VALLEY_GENESIS recipe=8 digest=845b1ddb nodes=\d+",visit),"Original Wildwood actual terrain identity missing"
    assert "LANTERN_FINAL_READINESS PASS" in visit,"Actual final live source adoption missing"
    draws,fallback=Compare.aspen_draws(visit)
    assert sum(n for (form,p),n in draws.items() if form)==8922,"Exact native source tree count missing"
    assert sum(fallback.values())==254,"Designated broader giant source count mismatch"
    return {"tree_draws":sum(n for (f,p),n in draws.items() if f),"alternate_giants":sum(fallback.values()),"young_roster":YoungAdoption.residual_roster(visit,aspen_trial=True)}

def trial_solver_evidence(text,expected_mode=0):
    selected=re.findall(r"LANTERN_WIND_SOLVER trial=1 previous=(\d+) active=(\d+)",text)
    restored=re.findall(r"LANTERN_WIND_SOLVER trial=0 previous=(\d+) restored=(\d+)",text)
    if len(selected)!=1 or selected[0][1]!=str(expected_mode) or restored!=[(selected[0][0],selected[0][0])]:
        raise RuntimeError("Exact scoped native trial wind-driver selection/restoration missing")
    return {"previous":int(selected[0][0]),"active":expected_mode,"restored":int(restored[0][1])}


def qualify_editor(job,engine,*,entry_only=False,native_alder_only=False,original_pivot_only=False,qualified_roster=False):
    if not job.get("editor_flight_gate") or not job.get("lantern_private"):raise RuntimeError("Exact private editor candidate required")
    require_job(job,engine,True);source=exact_source(job);project,identity=editor_identity(job,engine)
    trial=job["lantern_private"].get("aspen_trial") is True
    if bool(job["lantern_private"].get("native_alder_trial"))!=native_alder_only or (native_alder_only and (entry_only or not trial)):raise RuntimeError("Explicit focused native Alder diagnostic only")
    if bool(job["lantern_private"].get("original_pivot_trial"))!=original_pivot_only or (original_pivot_only and not native_alder_only):raise RuntimeError("Explicit original pivot diagnostic only")
    if entry_only and not trial:raise RuntimeError("Explicit Aspen trial entry admission only")
    if qualified_roster and (not trial or native_alder_only or entry_only or original_pivot_only):raise RuntimeError("Explicit isolated qualified roster diagnostic only")
    attempt=str(time.time_ns());tag=f"{job['id']:03}-Editor{'Entry' if entry_only else 'Wind'}-{attempt}"
    report=engine.LOG/(tag+".json")
    proof={"status":"BLOCKED","id":job["id"],"sha":job["sha"],"identity":identity,"source":source,
           "runtime":"editor_game","publication_authority":False,"aspen_trial":trial,"entry_only":entry_only,"scope":"Actual fixed-camera native render and source pathway; not CPU bone transforms or owner art approval."}
    try:
        profile=private_path(engine.ROOT/"Tests",engine.ROOT/"Tests"/f"BookRoute-Lantern{'Entry' if entry_only else 'Wind'}-{job['id']}-{attempt}")
        log=private_path(engine.LOG,engine.LOG/(tag+".log"));process=private_path(engine.LOG,engine.LOG/(tag+".process.log"))
        signal=private_path(engine.LOG,engine.LOG/(tag+".yield"))
        if any(x.exists() for x in (profile,log,process,signal)):raise RuntimeError("Fresh private wind profile required")
        engine.player_window();engine.preflight();require_job(job,engine,True)
        profile.mkdir(parents=True)
        palette=REPO/"Tools/Verdant/Lantern/Palette.json"
        commands=(AspenTrialWind.route(["SM_BlackAlder_Forest_04_PP"]) if original_pivot_only else AspenTrialWind.route(["SK_Forest04"]) if native_alder_only else AspenTrialWind.route(AspenTrialWind.qualified_names()) if qualified_roster else entry_route() if entry_only else AspenTrialWind.route() if trial else WindSpecies.route(palette));frame=int(commands.split(",")[-1].split(":")[0])
        args=[engine.UE/"Engine/Binaries/Win64/UnrealEditor.exe",project,job["map"],"-game","-NoLiveCoding","-NoAutoRecompile","-NoP4","-NoRestoreOpenAssets",
              "-GenesisPackageSmoke","-LanternTwinSmoke","-WaymarkTest","-BookRoute","-CoveMenuReview","-unattended","-RenderOffscreen","-NoSound","-SaveToUserDir",
              f"-UserDir={profile}",f"-abslog={log}","-NoSplash","-Windowed","-ForceRes","-ResX=1600","-ResY=900","-Deterministic","-fps=24",
              f"-seconds={frame//24+18}",f"-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES={frame+10}","-csvExecCmds="+commands]
        if trial:args.append("-LanternAspenTrial")
        if qualified_roster:args.append("-LanternQualifiedWindTrial")
        if native_alder_only:args.append("-LanternNativeAlderTrial")
        if original_pivot_only:args.extend(("-LanternOriginalPivotTrial","-LanternOriginalPivotRegular"))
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
        if trial:
            proof["wind_solver_trial"]=trial_solver_evidence(text,1 if native_alder_only else 0)
        if entry_only:
            proof["log_sha256"]=digest(log)
            if editor_identity(job,engine)!=(project,identity):raise RuntimeError("Native entry identity changed")
            try:proof["native"]=entry_evidence(text);proof["status"]="PASS"
            except AssertionError as exc:proof["status"]="FAIL";proof["error"]=str(exc)
            return proof
        proof["log_sha256"]=digest(log)
        rejected=re.search(r"LANTERN_VALIDATE_REJECT[^\r\n]*|GENESIS_NOTICE No safe landing[^\r\n]*|LANTERN_ROUTE command=\S+ ok=0",text)
        if rejected:proof.update(status="FAIL",error="Actual native wind route rejected: "+rejected.group(0));return proof
        if re.search(r"Invalid material .* used on Nanite static mesh|Default Material will be used in game|missing usage flag|WILDWOOD_REGROWTH fallback|LANDSCAPE stock fallback",text):raise RuntimeError("Actual native art fallback invalidates wind witness")
        native=AspenTrialWind.inspect(log,species=["SM_BlackAlder_Forest_04_PP"] if original_pivot_only else ["SK_Forest04"] if native_alder_only else AspenTrialWind.qualified_names() if qualified_roster else None,static=original_pivot_only) if trial else WindSpecies.inspect(log,palette,require_visual_bounds=True)
        if original_pivot_only:
            assert "LANTERN_ORIGINAL_PIVOT_TRIAL explicit=1 slots=5 source_material=1" in text
            assert re.search(r"LANTERN_ORIGINAL_PIVOT_BATCH count=[1-9][0-9]* material_wpo=1 regular=1",text)
            asset=native["source_species"][0]
            assert asset[0]=="/Game/BlackAlder/Geometry/PivotPainter/SM_BlackAlder_Forest_04_PP.SM_BlackAlder_Forest_04_PP" and "/Game/BlackAlder/Materials/PivotPainter/" in asset[1]
            proof["original_pivot_diagnostic_only"]=True
        elif native_alder_only:
            assert "LANTERN_NATIVE_ALDER_TRIAL explicit=1 bones=198 slots=5" in text
            assert re.search(r"LANTERN_NATIVE_ALDER_BATCH count=[1-9][0-9]* material_wpo=0",text)
            asset=native["source_species"][0]
            assert asset[0]=="/Game/Foundry/NativeWindStudy/SK_Forest04.SK_Forest04" and "/Game/Foundry/NativeWindStudy/Materials/" in asset[1]
            data=native["native_skeletal_data"][0]
            assert data["ref_bones"]==198 and data["chains"]==185 and data["groups"]==3
            proof["native_alder_diagnostic_only"]=True
        native["young_source_adoption"]=YoungAdoption.inspect(text.split("LANTERN_ROUTE command=LanternTwin ok=1",1)[1],aspen_trial=trial)
        if any(r["checked"]!=7 for r in native["visual_bounds"]):
            raise RuntimeError("Current meadow-aware seven-ray wind camera evidence required")
        native["retained_young_roster"]=YoungAdoption.residual_roster(text.split("LANTERN_ROUTE command=LanternTwin ok=1",1)[1],aspen_trial=trial)
        proof["residual_motion_required"]=native["retained_young_roster"]["residual_motion_required"]
        proof["promotion_ready"]=False
        # All actual Alder specimens must use the qualified derivative, not
        # only appear in source logs. Spruce must retain GPU-only provider.
        if not trial and any("/Game/BlackAlder/RuntimeWind/" not in row[1] for row in native["source_species"][:17]):
            raise RuntimeError("Actual near Alder material did not select rooted derivative")
        if qualified_roster:
            proof["qualified_roster_diagnostic_only"]=True
            proof["tree_draws"]=AspenTrialWind.qualified_mature_draws(text.split("LANTERN_ROUTE command=LanternTwin ok=1",1)[1])
            for row,name in zip(native["source_species"],AspenTrialWind.qualified_names()):
                species=name.removeprefix("Tree_").rsplit("_01_",1)[0]
                assert f"/Game/Megaplant_Library/Tree_{species}/Materials/" in row[1],row
        elif trial and not native_alder_only and any("/Game/Megaplant_Library/Tree_European_Aspen/Materials/" not in r[1] for r in native["source_species"][:4]):raise RuntimeError("Actual Aspen source materials missing")
        images=sorted((profile/"Saved"/"Screenshots").rglob("*.png"),key=lambda x:x.stat().st_mtime_ns)
        if len(images)!=len(native["source_species"])*6:raise RuntimeError("Wrong exact source-species screenshot frame count")
        for img in images:
            with Image.open(img) as im:
                if im.size!=(1600,900):raise RuntimeError("Native wind screenshot dimensions differ")
        proof["native"]=native;proof["log_sha256"]=digest(log);proof["results"]=[]
        for i,row in enumerate(native["source_species"]):
            try:result=verified_frames(row,images[i*6:i*6+6],native["projections"][2*i],native["visual_bounds"][i],trial=trial)
            except ValueError as exc:
                result={"asset":row[0],"status":"INSUFFICIENT_TEXTURE","reason":str(exc),
                    "frames":[{"path":str(x),"sha256":digest(x)} for x in images[i*6:i*6+6]]}
            proof["results"].append(result);engine.write(report,proof)
        if editor_identity(job,engine)!=(project,identity):raise RuntimeError("Native editor identity changed")
        proof["status"]="PASS" if all(row["status"]=="RENDERED_MOTION_OBSERVED" for row in proof["results"]) else "FAIL"
        if trial and not native_alder_only:
            # Keep separate verdicts even if first skeletal arm fails: this
            # can reveal the actual retained static motion in the same worker.
            proof["skeletal_status"]=proof["status"]
            residual=qualify_residual(job,engine,project,identity,native["retained_young_roster"],qualified_roster=qualified_roster)
            proof["residual"]=residual
            if residual["status"]=="YIELDED":proof["status"]="YIELDED"
            elif residual["status"] not in ("PASS","NO_RETAINED_STATIC_YOUNG"):proof["status"]="FAIL"
        proof["visual_review_required"]=True
        return proof
    except (OSError,RuntimeError,ValueError,AssertionError,KeyError,TimeoutError) as exc:
        proof["error"]=str(exc);return proof
    finally:engine.write(report,proof)
