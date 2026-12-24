"""Private, matched, native Lantern comparison publication qualification."""
from __future__ import annotations
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys

from LanternPrivate import beneath, sha

SITES = 12

def valid_captures(name, captures):
    # Genesis.BookRoute Frame itself writes two native menu captures,
    # followed by 12 scene sites, motion, and on Twin four wind frames
    # plus re-entry. Preserve and hash both menu frames independently.
    count = 20 if name == 'Twin' else 15
    return (len(captures) == count
            and captures[0]['sha256'] != captures[1]['sha256']
            and len({x['sha256'] for x in captures[2:15]}) >= SITES
            and (name != 'Twin' or captures[17]['sha256'] != captures[18]['sha256']))

def snapshot_saves(profile: Path) -> dict:
    directory = beneath(profile, profile / "Saved/SaveGames")
    if not directory.exists():
        return {}
    rows = {}
    for file in sorted(directory.glob("*.sav")):
        file = beneath(profile, file)
        if not file.is_file() or file.stat().st_size < 4:
            raise RuntimeError("Missing disposable save evidence")
        with file.open("rb") as stream:
            if stream.read(4) != b"GVAS":
                raise RuntimeError("Not an Unreal SaveGame file")
        rows[file.relative_to(profile).as_posix()] = sha(file)
    return rows

def prepare_seed(root: Path, profile: Path, control: Path, expected: dict) -> None:
    root = root.resolve()
    profile = beneath(root / "Tests", profile)
    control = beneath(root / "Tests", control)
    match = re.fullmatch(r"BookRoute-LanternTwin([0-9]{3,})", profile.name)
    if not match or control.name != "BookRoute-LanternControl" + match[1] or profile.exists():
        raise RuntimeError("Private matched profile required")
    if not expected or snapshot_saves(control) != expected:
        raise RuntimeError("Control did not produce an unchanged disposable seed save")
    for name, digest in expected.items():
        source = beneath(control, control / name)
        target = beneath(profile, profile / name)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        if sha(target) != digest:
            raise RuntimeError("Disposable save copy mismatch")
    if snapshot_saves(profile) != expected:
        raise RuntimeError("Unexpected disposable save set")

def screenshot_evidence(profile: Path) -> list[dict]:
    folder = beneath(profile, profile / "Saved/Screenshots/Windows")
    result = []
    for file in sorted(folder.glob("*.png")):
        file = beneath(profile, file)
        with file.open("rb") as stream:
            header = stream.read(24)
        if len(header) != 24 or header[:8] != b"\x89PNG\r\n\x1a\n" or header[12:16] != b"IHDR":
            raise RuntimeError("Invalid native screenshot")
        width,height = struct.unpack(">II",header[16:24])
        if (width,height) != (1280,720):
            raise RuntimeError("Matched capture has unexpected dimensions")
        result.append({"path":file.relative_to(profile).as_posix(),"sha256":sha(file),"width":width,"height":height})
    return result

def module(engine, job):
    path = engine.SRC / "Tests/Verdant/Lantern/Compare.py"
    original = subprocess.check_output(["git","show",job["sha"]+":Tests/Verdant/Lantern/Compare.py"])
    if path.read_bytes().replace(b"\r\n", b"\n") != original:
        raise RuntimeError("Native comparison code differs from exact queued source")
    young=path.with_name("YoungAdoption.py")
    expected_young=subprocess.check_output(["git","show",job["sha"]+":Tests/Verdant/Lantern/YoungAdoption.py"])
    if young.read_bytes().replace(b"\r\n",b"\n")!=expected_young:raise RuntimeError("Native young identity comparator differs from exact queued source")
    spec = importlib.util.spec_from_file_location("LanternCompare",path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod

def qualify_staged(job, engine, *, resume_control=False):
    if not job.get("lantern_private"):
        raise RuntimeError("Explicit private build required")
    ticket=job["lantern_private"];trial=ticket.get("aspen_trial") is True
    key=f"{job['id']:03}"
    mod=module(engine,job)
    exe=engine.SLOTS/str(job["id"])/"Windows/UnwrittenLands.exe"
    outputs={}
    seed=None
    for twin in (False,True):
        name="Twin" if twin else "Control"
        profile=engine.ROOT/"Tests"/f"BookRoute-Lantern{name}{key}"
        log=engine.LOG/f"{key}-Lantern{name}.log"
        process=engine.LOG/f"{key}-Lantern{name}Process.log"
        commands=mod.route(twin)
        frames=max(int(part.split(":",1)[0]) for part in commands.split(","))
        args=[exe,"-unattended","-RenderOffscreen","-NoSound","-BookRoute","-CoveMenuReview",
              "-WaymarkTest","-SaveToUserDir","-LanternTwinSmoke","-WildsAudit","-ReachAudit","-ReachVerify",
              f"-UserDir={profile}","-Windowed","-ForceRes","-ResX=1280","-ResY=720",
              "-Deterministic","-fps=24",f"-seconds={frames//24+12}","-NoIni",f"-abslog={log}",
              "-csvGpuStats","-csvCategories=GPUMem",f"-ExecCmds=CsvProfile FRAMES={frames+120}","-csvExecCmds="+commands]
        if twin and trial:args.append("-LanternAspenTrial")
        if twin and job.get("owner_v7_roster_preview"):args.append("-LanternQualifiedWindPreview")
        engine.player_window()
        engine.preflight()
        if twin:
            engine.run_smoke(args,process,lantern_seed=(outputs["Control"]["profile"],seed))
        else:
            engine.run_smoke(args,process,prior=job if resume_control else None)
        text=log.read_text(errors="replace")
        if commands not in text or text.count("Log file closed,") != 1:
            raise RuntimeError(f"Lantern {name} exact route or completed log missing")
        if not engine.matches_build(text,job) or "LogExit: Exiting." not in text or any(x in text for x in ("Fatal error","Ensure condition failed","GENESIS_SMOKE YIELD")):
            raise RuntimeError(f"Lantern {name} native exact-build proof failed")
        captures=screenshot_evidence(profile)
        if not valid_captures(name,captures):
            raise RuntimeError(f"Lantern {name} required native captures absent or duplicate")
        saves=snapshot_saves(profile)
        if not twin:
            seed=saves
            if not seed:
                raise RuntimeError("Control must create a disposable save for isolation test")
        elif saves!=seed:
            raise RuntimeError("Twin comparison mutated the copied disposable save")
        outputs[name]={"profile":profile,"log":log,"log_sha256":sha(log),"captures":captures,"save_sha256":saves}
    try:
        evidence=mod.inspect(outputs["Control"]["log"],outputs["Twin"]["log"],aspen_trial=trial,ground_ecology=ticket.get("ground_ecology_derived") is True,grass_opaque=ticket.get("grass_opaque_derived") is True,ground_organic=ticket.get("ground_organic_derived") is True,ground_finish=ticket.get("ground_organic_finish") is True,ground_glade=ticket.get("ground_organic_glade") is True,ground_upland=ticket.get("ground_organic_upland") is True,owner_v7_roster_preview=job.get("owner_v7_roster_preview") is True)
    except AssertionError as exc:
        # Both exact game routes have exited cleanly above; a real failed
        # qualification is terminal, not an ambiguous process interruption.
        raise engine.SmokeFailed('Completed native Lantern comparison rejected: '+str(exc)) from exc
    if not evidence or not evidence.get("regions") or not evidence.get("draws") or evidence.get("reentry")!="PASS":
        raise RuntimeError("Lantern identity and region proof incomplete")
    if {x["sha256"] for x in outputs["Control"]["captures"]}=={x["sha256"] for x in outputs["Twin"]["captures"]}:
        raise RuntimeError("Native comparison images identical")
    evidence["save_isolation"]="PASS, disposable copied saves byte-identical"
    evidence["render"]="Captured actual matched private sessions; visual review and uncapped profiling are independent."
    evidence["menu_captures"]=2
    evidence["qualification_harness_sha256"]=sha(Path(__file__))
    evidence["reused_exact_control"]=resume_control
    for output in outputs.values():
        output["profile"]=str(output["profile"])
        output["log"]=str(output["log"])
    result={"status":"PASS","aspen_trial":trial,"id":job["id"],"sha":job["sha"],"receipt_sha256":job["lantern_private"]["receipt_sha256"],"outputs":outputs,"evidence":evidence}
    engine.write(engine.LOG/(key+"-lantern-gate.json"),result)
    return proof_passed(job,result,engine)

def proof_passed(job,result,engine):
    try:
        if (result["status"],result["id"],result["sha"],result["receipt_sha256"]) != ("PASS",job["id"],job["sha"],job["lantern_private"]["receipt_sha256"]):
            return False
        if bool(result.get("aspen_trial")) != bool(job["lantern_private"].get("aspen_trial")):return False
        if result.get("aspen_trial") and not result["evidence"].get("aspen_trial",{}).get("explicit"):return False
        if bool(result["evidence"].get("aspen_trial",{}).get("owner_v7_roster_preview"))!=bool(job.get("owner_v7_roster_preview")):return False
        key=f"{job['id']:03}"
        outputs=result["outputs"]
        for name in ("Control","Twin"):
            row=outputs[name]
            profile=engine.ROOT/"Tests"/f"BookRoute-Lantern{name}{key}"
            log=engine.LOG/f"{key}-Lantern{name}.log"
            if not valid_captures(name,row["captures"]):
                return False
            if Path(row["profile"])!=profile or Path(row["log"])!=log or sha(log)!=row["log_sha256"] or screenshot_evidence(profile)!=row["captures"] or snapshot_saves(profile)!=row["save_sha256"]:
                return False
        return bool(outputs["Control"]["save_sha256"]) and outputs["Control"]["save_sha256"]==outputs["Twin"]["save_sha256"] and result["evidence"]["reentry"]=="PASS" and result["evidence"]["menu_captures"]==2 and result["evidence"]["qualification_harness_sha256"]==sha(Path(__file__)) and result["evidence"]["dynamic_wind_provider"]["gpu_only"] is True and result["evidence"]["save_isolation"].startswith("PASS")
    except (KeyError,TypeError,ValueError,OSError,RuntimeError):
        return False
