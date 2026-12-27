"""Core-operated Windows Development builds and leased, offscreen Windward tests."""
import argparse
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess as sp
import sys
import time
import uuid

import psutil

from FoundryResults import NAMES, outcomes
from Foundry import ROOT, git, write
from FoundryBatch import ID, HERE, require
import Package as host
import UnrealLease as lease

NATIVE = host.ROOT/"IntegrationNative"
PROJECT = NATIVE/"UnwrittenLands.uproject"
DLL = NATIVE/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll"
EDITOR = host.UE/"Engine/Binaries/Win64/UnrealEditor.exe"
SCRIPT = Path(__file__).resolve()


def load(path):
    return json.loads(path.read_bytes())


def external_player():
    # Host-specific games outside the normal Play/Showcase registry.
    path = ROOT/"PlayerProcesses.txt"
    if not path.exists():
        return False
    names = set(path.read_text(encoding="utf-8-sig").lower().splitlines())
    return any((p.info["name"] or "").lower() in names for p in psutil.process_iter(["name"]))


def busy():
    return lease.gaming_requested() or external_player() or lease.busy(profiling=True)


def verified(key, prepare=False):
    require(ID.fullmatch(key), "invalid batch")
    folder = ROOT/"Active"/key
    batch = load(folder/"batch.json")
    rev = git("rev-parse", "refs/foundry/"+key, cwd=HERE)
    require(batch["combined"] == rev and batch["batch"] == key, "revision mismatch")
    require(batch.get("profile")!="portable-beam-v1","Typed portable batch cannot enter native prepare/build/test")
    if batch.get("scheduler_claim") is not None:
        import FoundrySchedulerState as scheduler
        claim=scheduler.load(scheduler.claim_path(ROOT,batch["scheduler_claim"]))
        require(claim is not None,"Exact scheduler owner missing")
        scheduler.validate_frozen(ROOT,claim,batch)
    if prepare:
        require(not lease.gaming_requested(), "owner gaming gate")
        lease.reserve(2 << 30, 4 << 30)
        with host.lock("worker"), host.lock("registry"):
            require(not busy(), "busy")
            sizes = git("ls-tree", "-rl", rev, cwd=HERE).splitlines()
            require(sum(int(x.split()[3]) for x in sizes) < 256 << 20, "large source review")
            lfs = json.loads(git("lfs", "ls-files", "--json", rev, cwd=HERE))["files"]
            require(sum(x["size"] for x in lfs) < 1 << 30 and all(x["downloaded"] for x in lfs),
                    "stage LFS assets before admission")
            if not NATIVE.exists():
                git("worktree", "add", "--detach", "--no-checkout", str(NATIVE), rev, cwd=HERE)
                git("config", "--worktree", "core.sparseCheckout", "false", cwd=NATIVE)
                git("restore", "--source=HEAD", "--staged", "--worktree", "--", ".", cwd=NATIVE)
            else:
                require(not git("branch", "--show-current", cwd=NATIVE)
                        and not git("status", "--porcelain", cwd=NATIVE)
                        and git("rev-parse", "--git-common-dir", cwd=NATIVE) ==
                        git("rev-parse", "--path-format=absolute", "--git-common-dir", cwd=HERE),
                        "require clean isolated Foundry worktree")
                git("switch", "--detach", "--no-overwrite-ignore", rev, cwd=NATIVE)
    require(git("rev-parse", "HEAD", cwd=NATIVE) == rev and
            not git("status", "--porcelain", cwd=NATIVE), "prepare clean, frozen checkout")
    return batch, folder


def fingerprint():
    with DLL.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def build(batch, folder):
    proof = folder/"build.json"
    if proof.exists() and DLL.exists() and load(proof) == dict(combined=batch["combined"], dll=fingerprint()):
        print("Reusing", batch["combined"])
        return 0
    stamp = str(time.time_ns())
    log = folder/("build-"+stamp+".log")
    cmd = [str(host.UE/"Engine/Build/BatchFiles/Build.bat"), "UnwrittenLandsEditor",
           "Win64", "Development", "-Project="+str(PROJECT), "-MaxParallelActions=2",
           "-NoUBA", "-NoHotReloadFromIDE", "-Log="+str(log)]
    print(log, flush=True)
    code = lease.run("core", "FoundryBuild-"+batch["batch"], 16 << 30, 32 << 30, cmd, wait=15, extra_owner=external_player)
    if code == 0:
        verified(batch["batch"])
        write(proof, dict(combined=batch["combined"], dll=fingerprint()))
    return code


def launch(key, session, pair, phase, cases):
    if lease.gaming_requested():
        return 75
    # The lease watches this wrapper and exempts only its own offscreen child.
    require(ID.fullmatch(pair) and ID.fullmatch(session), "invalid session")
    require(os.environ.get("UNWRITTEN_REVIEW_YIELD"), "lease required")
    target = ROOT/"Results"/key/session
    profile = host.ROOT/"Tests"/("WayfinderTest-Foundry-"+pair)
    if phase == "Write":
        profile.mkdir()
    else:
        require(profile.is_dir() and profile.resolve() == profile, "missing private save")
    log = target/"Unreal.log"
    require(not log.exists(), "fresh log required")
    args = [EDITOR, PROJECT, "/Game/UnwrittenLands/Worlds/Maps/L_Windward",
            "-game", "-NoLiveCoding", "-NoAutoRecompile", "-NoP4", "-NoRestoreOpenAssets",
            "-unattended", "-RenderOffscreen", "-nosplash", "-NoSound", "-Windowed",
            "-ForceRes", "-ResX=1280", "-ResY=720", "-SaveToUserDir", "-WaymarkTest",
            "-WayfinderSkipFront", "-GenesisPackageSmoke", "-ExecCmds=t.MaxFPS 60",
            "-UserDir="+str(profile), "-abslog="+str(log), "-FoundryPhase="+phase,
            "-FoundryCases="+"+".join(cases)]
    if lease.gaming_requested() or external_player():
        return 75
    with (target/"process.log").open("xb") as out:
        with sp.Popen(args, stdout=out, stderr=sp.STDOUT) as child:
            try:
                write(target/"pid.json", dict(pid=child.pid, profile=str(profile),
                      started=psutil.Process(child.pid).create_time()))
                deadline = time.monotonic()+180+80*len(cases)
                signal = Path(os.environ["UNWRITTEN_REVIEW_YIELD"])
                while time.monotonic() < deadline:
                    try:
                        return child.wait(timeout=2)
                    except sp.TimeoutExpired:
                        if signal.exists() or lease.gaming_requested() or external_player():
                            return 75
                return 124
            finally:
                if child.poll() is None:
                    Path(os.environ["UNWRITTEN_REVIEW_YIELD"]).touch()
                    try:
                        child.wait(timeout=15)
                    except sp.TimeoutExpired:
                        child.terminate()
                        child.wait()


def session(batch, folder, pair, phase, cases, rows):
    key = batch["batch"]
    sid = uuid.uuid4().hex
    target = ROOT/"Results"/key/sid
    target.mkdir(parents=True)
    log = target/"Unreal.log"
    cmd = [sys.executable, "-B", str(SCRIPT), key, "_child", "--session", sid,
           "--pair", pair, "--phase", phase, "--cases", *cases]
    print(phase, target, flush=True)
    start = time.monotonic()
    code = 75
    if cases and not busy():
        code = lease.run("core", "Foundry-"+sid, 12 << 30, 8 << 30, cmd, wait=10, extra_owner=external_player)
    elapsed = round(time.monotonic()-start, 3)
    process = load(target/"pid.json") if (target/"pid.json").exists() else {}
    pid = process.get("pid")
    data = log.read_text(errors="replace") if log.exists() else ""
    results = outcomes(data, pid, cases, phase, code)
    digest = re.search(r"GENESIS_ISLAND digest=(\w+)", data)
    common = dict(started=process.get("started"), dll=load(folder/"build.json")["dll"],
                  map="L_Windward", mode="Development Editor -game", requestedResolution=[1280, 720],
                  islandDigest=digest.group(1) if digest else None, batch=key, combined=batch["combined"], session=sid, pair=pair, pid=pid,
                  phase=phase, exit=code, elapsed=elapsed, profile=process.get("profile"),
                  evidence=[str(log)] if log.exists() else [])
    write(target/"session.json", dict(**common, results=results))
    for row in rows:
        tests = []
        for test in row["tests"]:
            result = results.get(test)
            if result is None:
                why = ("no native check requested" if test == "none" else
                       "not selected, unsupported or prerequisite unavailable")
                result = dict(outcome="skipped", failure=why, seconds=None, actual=why)
            tests.append(dict(name=test, expected=row["expected"], **result))
        write(target/(row["id"]+".json"), dict(**common, project=row["project"],
              revision=row["commit"], id=row["id"], tests=tests))
    print(pid, elapsed, results, flush=True)
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("batch")
    parser.add_argument("action", choices=["prepare", "build", "test", "play", "_child"])
    parser.add_argument("--cases", nargs="+", choices=(*NAMES,"Fault"))
    parser.add_argument("--fault", action="store_true")
    parser.add_argument("--pair")
    parser.add_argument("--session")
    parser.add_argument("--phase", choices=["Write", "Read"])
    a = parser.parse_args()
    if lease.gaming_requested():
        print("Deferred by owner gaming gate")
        return 75
    batch, folder = verified(a.batch, a.action == "prepare")
    os.chdir(NATIVE)
    if a.action == "prepare":
        return 0
    require(batch["profile"] == "default", "separate startup configuration required")
    require((NATIVE/"Content/ThirdPerson/Blueprints/BP_ThirdPersonGameMode.uasset").is_file()
            and (NATIVE/"Content/Characters").is_dir(), "stage licensed template privately")
    if a.action == "build":
        if busy():
            print("Deferred to existing session or compiler")
            return 75
        return build(batch, folder)
    require(load(folder/"build.json") == dict(combined=batch["combined"], dll=fingerprint()),
            "build this revision first")
    if a.action == "play":
        profile = host.ROOT/"Tests"/("Development-"+a.batch)
        lease.reserve(12 << 30, 8 << 30)
        with host.lock("registry"):
            require(not busy(), "other session active")
            sp.Popen([EDITOR, PROJECT, "-game", "-NoLiveCoding", "-NoAutoRecompile",
                      "-NoP4", "-SaveToUserDir", "-UserDir="+str(profile)])
        return 0
    if a.action == "_child":
        return launch(a.batch, a.session, a.pair, a.phase, a.cases)
    lease.reserve(32 << 20, 16 << 20)
    require(all(ID.fullmatch(k) for k in batch["ids"]), "invalid submission id")
    rows = [load(folder/(k+".json")) for k in batch["ids"]]
    require("Fault" not in (a.cases or []), "use --fault")
    selected = a.cases or [name for name in NAMES if any(name in r["tests"] for r in rows)]
    require(len(selected) == len(set(selected)), "unique probes only")
    pair = uuid.uuid4().hex
    write_cases = (["Fault"] if a.fault else []) + selected
    saved = session(batch, folder, pair, "Write", write_cases, rows)
    if any(r["outcome"] in ("interrupted", "blocked") for r in saved.values()):
        return 75
    restore = [name for name in selected if saved[name]["outcome"] == "pass"]
    if not restore:
        return 1
    read = session(batch, folder, pair, "Read", restore, rows)
    if any(r["outcome"] in ("interrupted", "blocked") for r in read.values()):
        return 75
    return int(len(restore) != len(selected) or any(r["outcome"] != "pass" for r in read.values())
               or (a.fault and saved["Fault"]["outcome"] != "fail"))


if __name__ == "__main__":
    sys.exit(main())
