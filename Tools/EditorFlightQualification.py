"""Early actual Unreal Editor standalone game flight gate. Canonical worker only."""
import hashlib
import json
import math
from pathlib import Path
import re
import subprocess
import time

import PracticeQualification as Q
import Retention

# Existing real-controller probes, not a substitute for the full packaged gate.
# All are required on the requested Living Air/Sparrow revision.
PLAN=(
    ("KestrelCruise","Cruise","KESTREL_CRUISE PASS"),
    ("KestrelFlare","FlareCalm","KESTREL_FLARE PASS"),
    ("KestrelNatural","Natural","KESTREL_NATURAL PASS"),
    ("KestrelBank","Bank","KESTREL_BANK PASS"),
    ("KestrelMouse","Mouse","KESTREL_MOUSE PASS"),
    ("KestrelFlight","","KESTREL_NATIVE_PROBE PASS"),
    ("KestrelLowJump","LowJump","KESTREL_LOW_JUMP PASS"),
    ("KestrelLivingStallStraight","LivingStallStraight","LIVING_STALL_RECOVERY PASS"),
    ("KestrelLivingStallBank","LivingStallBank","LIVING_STALL_RECOVERY PASS"),
    ("KestrelLivingSwoop","LivingSwoop","LIVING_SWOOP PASS"),
    ("KestrelLivingHighDive","LivingHighDive","LIVING_SWOOP PASS"),
)


def digest(path):
    h=hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda:stream.read(1<<20),b""):h.update(block)
    return h.hexdigest()


FLIGHT_PREFIXES=(
    "Source/UnwrittenLands/Kestrel/","Source/UnwrittenLands/Atmosphere/",
    "Source/UnwrittenLands/Character/","Source/UnwrittenLands/Landscape/",
    "Source/UnwrittenLands/Hydrology/","Source/UnwrittenLands/Verdant/",
    "Tests/Kestrel/",
)
FLIGHT_EXACT=(
    "Source/UnwrittenLands/Horizon.cpp","Source/UnwrittenLands/Horizon.h",
    "Source/UnwrittenLands/Keybinds.cpp","Source/UnwrittenLands/UI/WayfinderMenu.cpp",
    "Source/UnwrittenLands/UI/WayfinderOptions.cpp","Source/UnwrittenLands/UI/WayfinderPreferences.cpp",
    "Source/UnwrittenLands/UI/WayfinderPreferences.h","Source/UnwrittenLands/UI/WayfinderHUD.cpp",
    "Source/UnwrittenLands/UI/WayfinderHUD.h","Config/DefaultEngine.ini","Config/DefaultGame.ini",
    "Config/DefaultInput.ini","Tools/PracticeQualification.py","Tools/LivingAirQualification.py",
    "Tools/EditorFlightQualification.py",
)


def flight_changes(stable,revision,*,preview=False):
    """Return exact affected paths; even missing ancestry must not bypass a release gate."""
    if preview:return ()
    if not all(isinstance(x,str) and re.fullmatch("[a-f0-9]{40}",x) for x in (stable,revision)):
        raise RuntimeError("Exact stable and candidate revisions required for flight release admission")
    try:
        raw=subprocess.check_output(["git","diff","--name-only","-z","--no-renames",stable,revision,"--"])
    except (OSError,subprocess.CalledProcessError) as exc:
        raise RuntimeError("Cannot prove flight-relevant changes against last stable revision") from exc
    paths=raw.decode("utf-8",errors="strict").strip("\0").split("\0")
    return tuple(sorted({path for path in paths if path in FLIGHT_EXACT or path.startswith(FLIGHT_PREFIXES)}))


def admission(stable,revision,*,preview=False,explicit=False):
    paths=flight_changes(stable,revision,preview=preview)
    return (not preview and (bool(paths) or explicit)),paths


def source_has_plan(sha):
    text=subprocess.check_output(["git","show",sha+":Source/UnwrittenLands/Kestrel/KestrelPackageProbe.cpp"],text=True)
    return all('TEXT("'+mode+'")' in text for _,mode,_ in PLAN if mode)


def verify_active(job,engine,already_qualified=False):
    if hasattr(engine,"validate_snapshot_owner"):engine.validate_snapshot_owner(job)
    seq=job["id"];key=f"{seq:03}";slot=engine.SLOTS/str(seq)
    if not engine.D_ONLY or job.get("editor_flight_gate") is not True or not job.get("build_identity"):
        raise RuntimeError("Exact opted-in D-only editor flight gate required")
    if engine.load(engine.ACTIVE)!=job or engine.load(engine.LOG/f"{key}-request.json")!=job or engine.load(slot/"receipt.json")!=job or engine.load(engine.LATEST)["id"]>=seq:
        raise RuntimeError("Active job identity changed")
    if {x.name for x in slot.iterdir()}!={"receipt.json"} or (not already_qualified and any((engine.LOG/f"{key}-{tag}.log").exists() for tag in ("UAT","Game"))):
        raise RuntimeError("Early gate must precede game compilation/cooking and staging")
    for path in (engine.ROOT,engine.SRC,slot,slot/"receipt.json",engine.ACTIVE):
        Retention.regular(path)


def editor_identity(job,engine,already_qualified=False):
    verify_active(job,engine,already_qualified)
    key=f"{job['id']:03}"
    # Retry compilation writes a separate serial log; accept only successful editor compilation.
    logs=[engine.LOG/f"{key}-Editor{suffix}.log" for suffix in ("-serial","")]
    success=next((p for p in logs if p.is_file() and "Result: Succeeded" in p.read_text(errors="replace")),None)
    if success is None:raise RuntimeError("Successful exact editor build missing")
    project=engine.SRC/"UnwrittenLands.uproject"
    stamp=engine.SRC/"Intermediate/GenesisBuild.h"
    binary=engine.SRC/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll"
    for path in (project,stamp,binary,success):
        Retention.regular(path)
        if not path.is_file():raise RuntimeError("Missing editor candidate artifact "+str(path))
    if stamp.read_bytes()!=engine.build_header(job).encode("ascii"):
        raise RuntimeError("Editor runtime source stamp differs from job")
    if not source_has_plan(job["sha"]):raise RuntimeError("Requested source lacks required real glider modes")
    for name in ("EditorFlightQualification.py","PracticeQualification.py"):
        expected=subprocess.check_output(["git","show",job["sha"]+":Tools/"+name])
        if (Path(__file__).parent/name).read_bytes().replace(b"\r\n",b"\n")!=expected:
            raise RuntimeError("Gate code differs from exact queued source")
    return project,{"project_sha256":digest(project),"stamp_sha256":digest(stamp),"editor_dll_sha256":digest(binary),"editor_build_log_sha256":digest(success)}


def genuine_native_failure(data,code,exact):
    # Editor executable returns native RequestExitWithStatus(...,1) directly.
    # A packaged bootstrap may return 0 despite a recorded failed assertion.
    return (exact and code in (0,1) and "LogExit: Exiting." in data and
            "KESTREL_NATIVE_PROBE FAIL " in data and "Fatal error" not in data and
            "Ensure condition failed" not in data and "GENESIS_SMOKE YIELD" not in data)


def flight_metrics(mode,data):
    if mode.startswith("LivingStall"):
        matches=list(re.finditer(r"LIVING_STALL_WITNESS turn=(\d+) release=(\d+) bank_release=(\d+) after_s=([\d.]+) zero_s=([\d.]+) alpha_max=([\d.]+) bank_max=([\d.]+) recovery_s=([\d.]+) vertical_air=([-\d.]+) range_m=([\d.]+)",data))
        if not matches:return None
        m=matches[-1]
        turn,released,banked=map(int,m.groups()[:3])
        after,zero,alpha,bank,recovery,air,distance=map(float,m.groups()[3:])
        if not (turn==int(mode.endswith("Bank")) and released==1 and (not turn or banked==1 and bank>12) and after>=3 and zero<=.55 and alpha<55 and air>.2 and distance>25):return None
        return dict(turn=bool(turn),after_s=after,zero_s=zero,alpha_max=alpha,bank_max=bank,recovery_s=recovery,vertical_air=air,range_m=distance)
    if mode in ("LivingSwoop","LivingHighDive"):
        m=re.search(r"LIVING_SWOOP PASS rise_m=([\d.]+) climb_ms=([\d.]+) speed_before=([\d.]+) speed_min=([\d.]+) dry_landing=1",data)
        if not m:return None
        rise,climb,before,low=map(float,m.groups())
        if not (rise>.3 and climb>.6 and before>=(40 if mode=="LivingHighDive" else 20) and before-low>1 and low>0):return None
        return dict(rise_m=rise,climb_ms=climb,speed_before=before,speed_min=low,dry_landing=True)
    return {}


def proof_passed(job,proof,identity):
    try:
        return (proof["id"]==job["id"] and proof["sha"]==job["sha"] and proof["runtime"]=="editor_game" and proof["identity"]==identity and
                [x["name"] for x in proof["results"]]==[x[0] for x in PLAN] and
                all(r["status"]=="pass" and r["runtime"]=="editor_game" and r["exit"]==0 and r["token"]==plan[2] and
                    (plan[0]!="KestrelNatural" or Q.valid_natural_receipt(r)) and
                    (not plan[1].startswith("Living") or bool(r.get("flight_metrics"))) for r,plan in zip(proof["results"],PLAN)))
    except (TypeError,KeyError,AttributeError):return False


def qualify(job,engine):
    """Caller is the existing canonical package worker holding the worker lock."""
    seq=job["id"];gate=engine.LOG/f"{seq:03}-editor-flight-gate.json"
    prior=engine.load(gate) if gate.exists() else {}
    project,identity=editor_identity(job,engine,prior.get("status")=="pass")
    if prior:
        if prior.get("status")=="fail":
            if prior.get("id")!=seq or prior.get("sha")!=job["sha"] or prior.get("identity")!=identity:
                raise RuntimeError("Mismatched failed early gate receipt")
            return False
        if prior.get("status")=="pass" and proof_passed(job,prior,identity):return True
        # Interruption receipts cannot be silently reused as results.
        if prior.get("status")!="yielded":raise RuntimeError("Invalid early editor flight receipt")
    attempt=str(time.time_ns())
    report=engine.LOG/f"{seq:03}-EditorFlight-{attempt}.json"
    proof=dict(id=seq,sha=job["sha"],runtime="editor_game",identity=identity,results=[],interrupted_attempts=[],status="running")
    for name,mode,token in PLAN:
        engine.player_window();engine.preflight();verify_active(job,engine)
        for index in range(Q.MAX_HITCH_RETRIES+1):
            suffix=f"{attempt}-editor"+(f"-hitch{index}" if index else "")
            profile=engine.ROOT/"Tests"/f"WayfinderTest-Kestrel-{mode or 'Flight'}-{seq}-{suffix}"
            if profile.exists():raise RuntimeError("Fresh private editor profile required")
            arg="-GenesisKestrelProbe"+("="+mode if mode else "")
            result=Q.phase(job,profile,name,arg,token,suffix,engine,editor_project=project)
            if result.get("status")=="fail" and result.get("retry_reason")=="unsafe_frame_delta" and index<Q.MAX_HITCH_RETRIES:
                proof["interrupted_attempts"].append(result);engine.write(report,proof)
                engine.player_window();engine.preflight();verify_active(job,engine)
                continue
            break
        if mode=="FlareCalm":
            for ordinal in (1,2):
                if result.get("status")!="fail" or not result.get("log"):break
                data=Path(result["log"]).read_text(errors="replace")
                if not genuine_native_failure(data,result.get("exit"),engine.matches_build(data,job)) or not Q.retryable_flare_route(data):break
                if not (" calm=1" in data and "KESTREL_WING_CONTACT sweep" in data and "pose_clear=0" in data):break
                proof["interrupted_attempts"].append(result);engine.write(report,proof)
                engine.player_window();engine.preflight();verify_active(job,engine)
                suffix=f"{attempt}-editor-alt{ordinal}"
                profile=engine.ROOT/"Tests"/f"WayfinderTest-Kestrel-FlareAlt{ordinal}-{seq}-{suffix}"
                if profile.exists():raise RuntimeError("Fresh private alternate flare profile required")
                result=Q.phase(job,profile,name,f"-GenesisKestrelProbe=FlareAlt{ordinal}",token,suffix,engine,editor_project=project)
        if mode=="FlareCalm" and result.get("status")=="pass":
            data=Path(result["log"]).read_text(errors="replace")
            if not ("KESTREL_NATIVE_PROBE PASS" in data and "KESTREL_NATIVE_PROBE FAIL " not in data and
                    ("LIVING_CALM PASS" in data or "-editor-alt" in Path(result["log"]).name)):
                result["status"]="fail"
        if result.get("status")=="pass":
            data=Path(result["log"]).read_text(errors="replace")
            if "KESTREL_NATIVE_PROBE PASS " not in data:
                result["status"]="fail";result["evidence_failure"]="missing final native success"
            elif mode.startswith("Living"):
                result["flight_metrics"]=flight_metrics(mode,data)
                if not result["flight_metrics"] or (mode in ("LivingSwoop","LivingHighDive") and "LIVING_CALM PASS" not in data):
                    result["status"]="fail";result["evidence_failure"]="native metrics or calm witness invalid"
        proof["results"].append(result)
        print(json.dumps(result),flush=True);engine.write(report,proof)
        if result.get("status")=="yielded":
            proof["status"]="yielded";engine.write(report,proof);engine.write(gate,proof)
            return None
        if result.get("status")!="pass":
            # Continue independent genuine native product failures, but not a
            # lost executable/lease, unreadable log, crash or ambiguous identity.
            data=Path(result["log"]).read_text(errors="replace") if result.get("log") else ""
            exact=engine.matches_build(data,job)
            missing_witness=(exact and result.get("exit")==0 and "LogExit: Exiting." in data and "KESTREL_NATIVE_PROBE PASS " in data and "Fatal error" not in data and "Ensure condition failed" not in data)
            if not (genuine_native_failure(data,result.get("exit"),exact) or missing_witness):
                proof["status"]="blocked";engine.write(report,proof);engine.write(gate,proof)
                raise RuntimeError("Early native flight infrastructure or identity failed; partial evidence preserved")
            print("Recorded native flight failure; continuing independent probe matrix",name,flush=True)
    _,after=editor_identity(job,engine)
    if after!=identity:raise RuntimeError("Early native identity changed")
    if any(r.get("status")!="pass" for r in proof["results"]):
        proof["status"]="fail";engine.write(report,proof);engine.write(gate,proof)
        return False
    if not proof_passed(job,proof,identity):raise RuntimeError("Early complete proof invalid")
    proof["status"]="pass";engine.write(report,proof);engine.write(gate,proof)
    return True

def qualify_artisan(job,engine):
    """Real pre-cook stock browser and crafting; preserve exact failed evidence."""
    seq=job["id"]
    gate=engine.LOG/f"{seq:03}-editor-artisan-gate.json"
    prior=engine.load(gate) if gate.exists() else {}
    project,identity=editor_identity(job,engine)
    if prior and prior.get("status") in ("PASS","FAIL"):
        if prior.get("id")!=seq or prior.get("sha")!=job["sha"] or prior.get("identity")!=identity:
            raise RuntimeError("Mismatched editor Artisan receipt")
        for row in prior["results"]:
            if digest(Path(row["log"]))!=row["log_sha256"]:raise RuntimeError("Changed native Artisan log")
        return prior["status"]
    engine.player_window();engine.preflight();verify_active(job,engine)
    attempt=f"{time.time_ns()}-editor-artisan"
    profile=engine.ROOT/"Tests"/f"WayfinderTest-Artisan-{seq}-{attempt}"
    if profile.exists():raise RuntimeError("Fresh private Artisan profile required")
    result=Q.phase(job,profile,"ArtisanBasket","-GenesisArtisanBasketProbe","ARTISAN_BASKET_NATIVE_PROBE PASS",attempt,engine,editor_project=project)
    if result["status"]=="yielded":return "YIELDED"
    data=Path(result["log"]).read_text(errors="replace")
    if not (engine.matches_build(data,job) and "LogExit: Exiting." in data and "Fatal error" not in data):
        raise RuntimeError("Native Artisan exit or identity uncertain")
    if result["status"]=="pass" and not all(token in data for token in ("ARTISAN_GAMEPLAY_PACK_CRAFT PASS","ARTISAN_NATIVE_STOCK PASS","ARTISAN_NATIVE_REVERSE PASS")):
        result["status"]="fail"
    result["log_sha256"]=digest(Path(result["log"]))
    proof=dict(id=seq,sha=job["sha"],runtime="editor_game",identity=identity,results=[result],status=result["status"].upper())
    engine.write(gate,proof);print(json.dumps(proof),flush=True)
    return proof["status"]
