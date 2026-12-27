"""One explicitly reviewed isolated Foundry Kestrel case; never a Write/Read group."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import subprocess as sp
import sys
import time
import uuid

KIND = "foundry_kestrel_isolated_v1"
CASE = "KestrelLivingCollision"
MODE = "LivingCollision"
DEADLINE_SECONDS = 260

# Exact source capability, not an inferred match from a contribution name.
CAPABILITIES = ("Mode==TEXT(\"LivingCollision\")",
                "LIVING_THIN_OBSTACLE_ARM actual=1 thickness_cm=2.0",
                "LIVING_THIN_OBSTACLE_RESPONSE folded=1",
                "isolated thin wing-obstacle response",
                "UNWRITTEN_SMOKE_SIGNAL")
ARM = re.compile(r"LIVING_THIN_OBSTACLE_ARM actual=1 thickness_cm=2\.0 point=.+ speed_ms=(\d+(?:\.\d+)?)$")
CONTACT = re.compile(r"KESTREL_WING_CONTACT sweep panel=(\d+) actor=LivingAirThinObstacle component=\S+ open=(\d+(?:\.\d+)?) impact=.+$")
RESPONSE = re.compile(r"LIVING_THIN_OBSTACLE_RESPONSE folded=1 elapsed_s=(\d+(?:\.\d+)?)$")
TERMINAL = re.compile(r"KESTREL_NATIVE_PROBE (PASS|FAIL) (.+) max_lift=(\d+(?:\.\d+)?)$")
EXIT = re.compile(r"LogExit: Exiting\.?$")
# Every occurrence of a relevant marker must parse, including malformed or
# contradictory terminal lines which cannot disappear from the sequence.
EVENTS = (("arm", "LIVING_THIN_OBSTACLE_ARM", ARM),
          ("contact", "KESTREL_WING_CONTACT", CONTACT),
          ("response", "LIVING_THIN_OBSTACLE_RESPONSE", RESPONSE),
          ("terminal", "KESTREL_NATIVE_PROBE PASS", TERMINAL),
          ("terminal", "KESTREL_NATIVE_PROBE FAIL", TERMINAL),
          ("exit", "LogExit: Exiting", EXIT))
PANEL_COUNT = 7  # exact WingClearance.h PanelClearance::Panels for this adapter


def supports(source):
    return all(marker in source for marker in CAPABILITIES)


def outcome(data, pid, code):
    result = dict(outcome="fail", actual="incomplete/inconsistent isolated native evidence",
                  seconds=None, failure="incomplete/inconsistent isolated native evidence")
    # Python bool compares equal to int and is an int subclass; reject it,
    # nonintegral metadata and nonpositive PIDs before interpreting any log.
    if type(code) is not int or (pid is not None and (type(pid) is not int or pid<=0)):
        return result
    if type(data) is not str:
        return result
    if code in (75, 124) or "YIELD player" in data:
        reason = "lease unavailable" if pid is None else "yield or timeout"
        return dict(outcome="blocked" if pid is None else "interrupted",
                    actual=reason, seconds=None, failure=reason)
    if pid is None:
        return result
    markers = []
    for line in data.splitlines():
        if sum(line.count(prefix) for _,prefix,_ in EVENTS)>1:
            markers.append(("malformed", ("multiple markers", line[:512])))
            continue
        for name, prefix, pattern in EVENTS:
            if prefix in line:
                match = pattern.search(line)
                markers.append((name, match.groups()) if match else ("malformed", (name, line[:512])))
                break
    result["observed"] = markers
    if ("Fatal error" in data or "Ensure condition failed" in data
            or "KESTREL_NATIVE_PROBE refused unsafe profile" in data
            or code not in (0, 1)):
        return result
    names = [m[0] for m in markers]
    # Exactly one ordered terminal followed by exactly one actual clean exit.
    # A native FAIL is a useful failure reason only when itself unambiguous.
    if ("malformed" not in names and names.count("terminal")==1
            and names.count("exit")==1 and names[-2:]==["terminal","exit"]
            and markers[-2][1][0]=="FAIL"):
        return dict(**{**result, "actual": markers[-2][1][1], "failure": markers[-2][1][1]})
    if names != ["arm", "contact", "response", "terminal", "exit"] or code != 0:
        return result
    arm, contact, response, terminal, _exit = (m[1] for m in markers)
    try:
        speed, opening, elapsed, lift = map(float, (arm[0],contact[1],response[0],terminal[2]))
        panel = int(contact[0])
    except (ValueError, OverflowError):
        return result
    if (not all(map(math.isfinite,(speed,opening,elapsed,lift)))
            or speed<=0 or not 0<=panel<PANEL_COUNT or not .99<=opening<=1.
            or not 0<elapsed<=3
            or terminal[:2]!=("PASS", "isolated thin wing-obstacle response")
            or lift<=0):
        return result
    return dict(outcome="pass", actual="actual named thin obstacle swept contact and loaded wing fold",
                seconds=elapsed, failure=None, observed=markers,
                isolated=True, persistence=False, dry_landing=False, flight_feel=False)


def admit(batch_id):
    # Reuse the exact frozen revision and DLL admission of FoundryNative.
    import FoundryNative as native
    batch, folder = native.verified(batch_id)
    native.require(batch["profile"]=="default", "separate startup configuration required")
    native.require(native.load(folder/"build.json")==dict(combined=batch["combined"],
                                                          dll=native.fingerprint()),
                   "build this exact revision first")
    native.require((native.NATIVE/"Content/ThirdPerson/Blueprints/BP_ThirdPersonGameMode.uasset").is_file()
                   and (native.NATIVE/"Content/Characters").is_dir(), "private template absent")
    native.require(all(native.ID.fullmatch(item) for item in batch["ids"]), "invalid contribution identifier")
    rows = [native.load(folder/(item+".json")) for item in batch["ids"]]
    native.require(all(row["id"]==item for item,row in zip(batch["ids"],rows)), "contribution identifier mismatch")
    native.require(any(CASE in row["tests"] for row in rows), "no reviewed Kestrel case requested")
    return native,batch,folder,rows


def source_supported(native):
    path=native.NATIVE/"Source/UnwrittenLands/Kestrel/KestrelPackageProbe.cpp"
    panels=path.with_name("WingClearance.h")
    return (path.is_file() and panels.is_file() and supports(path.read_text(encoding="utf-8"))
            and "std::array<PanelBox,7> Panels" in panels.read_text(encoding="utf-8"))


def launch(native,batch_id,session):
    # Invoked only from the existing leased runner. Alias its actual yield
    # signal for the standalone Kestrel native guard; never make a second lease.
    import psutil
    native.require(native.ID.fullmatch(session), "invalid session")
    signal=Path(os.environ.get("UNWRITTEN_REVIEW_YIELD",""))
    native.require(signal.is_absolute() and signal.suffix==".yield"
                   and signal.parent==native.host.LOG
                   and os.environ.get("UNWRITTEN_REVIEW_ROOT")==str(native.host.ROOT)
                   and not signal.exists(), "existing exact review lease required")
    target=native.ROOT/"Results"/batch_id/session
    native.require(target.is_dir() and target.resolve()==target, "invalid fresh result folder")
    native.require(source_supported(native), "frozen source lacks exact isolated collision mode")
    if native.external_player():
        return 75
    profile=native.host.ROOT/"Tests"/("WayfinderTest-Kestrel-Foundry-"+session)
    profile.mkdir()
    log=target/"Unreal.log"
    native.require(not log.exists(), "fresh log required")
    args=[native.EDITOR,native.PROJECT,"/Game/UnwrittenLands/Worlds/Maps/L_Windward","-game",
          "-NoLiveCoding","-NoAutoRecompile","-NoP4","-NoRestoreOpenAssets","-unattended",
          "-RenderOffscreen","-nosplash","-NoSound","-Windowed","-ForceRes","-ResX=1280","-ResY=720",
          "-SaveToUserDir","-WaymarkTest","-WayfinderSkipFront","-GenesisPackageSmoke","-ExecCmds=t.MaxFPS 60",
          "-UserDir="+str(profile),"-abslog="+str(log),"-GenesisKestrelProbe="+MODE]
    env={**os.environ,"UNWRITTEN_SMOKE_SIGNAL":str(signal)}
    with (target/"process.log").open("xb") as out:
        with sp.Popen(args,stdout=out,stderr=sp.STDOUT,env=env) as child:
            try:
                native.write(target/"pid.json",dict(pid=child.pid,profile=str(profile),
                             started=psutil.Process(child.pid).create_time()))
                deadline=time.monotonic()+DEADLINE_SECONDS
                while time.monotonic()<deadline:
                    try:
                        return child.wait(timeout=2)
                    except sp.TimeoutExpired:
                        if signal.exists() or native.external_player():
                            return 75
                return 124
            finally:
                if child.poll() is None:
                    signal.touch()
                    try:
                        child.wait(timeout=15)
                    except sp.TimeoutExpired:
                        # Only this wrapper's own exact child; no global kill.
                        child.terminate()
                        child.wait()


def run(native,batch,folder,rows):
    sid=uuid.uuid4().hex
    target=native.ROOT/"Results"/batch["batch"]/sid
    target.mkdir(parents=True)
    started=time.monotonic()
    supported=source_supported(native)
    if not supported:
        code=75
        result=dict(outcome="blocked",actual="frozen source lacks exact LivingCollision capability",
                    seconds=None,failure="review and integrate supported Kestrel source first")
    else:
        code=75
        if not native.busy():
            cmd=[sys.executable,"-B",str(Path(__file__).resolve()),batch["batch"],"_child","--session",sid]
            # Existing reviewed Foundry session lease and storage allowances.
            code=native.lease.run("core","FoundryKestrel-"+sid,12<<30,8<<30,cmd,wait=10)
        process=native.load(target/"pid.json") if (target/"pid.json").exists() else {}
        log=target/"Unreal.log"
        result=outcome(log.read_text(errors="replace") if log.exists() else "",process.get("pid"),code)
    process=native.load(target/"pid.json") if (target/"pid.json").exists() else {}
    log=target/"Unreal.log"
    digest=hashlib.sha256(log.read_bytes()).hexdigest() if log.exists() else None
    common=dict(kind=KIND,map="L_Windward",phase="Standalone",isolated=True,
                mode="Development Editor -game",nativeMode=MODE,requestedResolution=[1280,720],
                batch=batch["batch"],combined=batch["combined"],dll=native.load(folder/"build.json")["dll"],
                session=sid,pid=process.get("pid"),profile=process.get("profile"),started=process.get("started"),
                exit=code,elapsed=round(time.monotonic()-started,3),rawLogSha256=digest,
                evidence=[str(log)] if log.exists() else [],
                unsupported=["grouped world reset", "save persistence", "dry landing",
                             "hitch recovery", "flight feel", "display cadence", "owner acceptance"])
    native.write(target/"session.json",dict(**common,results={CASE:result}))
    for row in rows:
        if CASE in row["tests"]:
            native.write(target/(row["id"]+".json"),dict(**common,project=row["project"],revision=row["commit"],
                         id=row["id"],tests=[dict(name=CASE,expected=row["expected"],**result)]))
    print(sid,result,flush=True)
    return 0 if result["outcome"]=="pass" else 75 if result["outcome"] in ("interrupted","blocked") else 1


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("batch")
    parser.add_argument("action",choices=["inspect","test","_child"])
    parser.add_argument("--session")
    args=parser.parse_args()
    native,batch,folder,rows=admit(args.batch)
    if args.action=="inspect":
        print(json.dumps(dict(kind=KIND,case=CASE,combined=batch["combined"],
                              sourceSupported=source_supported(native),native=False)))
        return 0 if source_supported(native) else 75
    os.chdir(native.NATIVE)
    if args.action=="_child":
        return launch(native,args.batch,args.session)
    return run(native,batch,folder,rows)


if __name__=="__main__":
    sys.exit(main())
