"""Run one short private 093+ Windward profile under the existing primary lease."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import time

import psutil

from . import PlayPlan


BASE = "3bee5cec279109eb5943fbe39254c03a4e7525ab"
NATIVE = ("t.MaxFPS 0", "r.VSync 0", "r.DynamicRes.OperationMode 0",
          "r.ScreenPercentage 100", "r.SecondaryScreenPercentage.GameViewport 100",
          "r.GPUCsvStatsEnabled 1")
CHECK = ("t.MaxFPS", "r.VSync", "r.DynamicRes.OperationMode", "r.ScreenPercentage",
         "r.SecondaryScreenPercentage.GameViewport", "r.GPUCsvStatsEnabled", "sg.ShadowQuality",
         "r.PSO.PrecompileThreadPoolSizeMax", "r.PSO.PrecompileThreadPoolPercentOfHardwareThreads",
         "r.PSO.PrecompileThreadPoolSize", "r.PSOPrecaching", "r.PSOPrecache.GlobalShaders",
         "r.RDG.AsyncCompute", "r.TSR.AsyncCompute", "r.TSR.History.ScreenPercentage",
         "r.Shadow.Virtual.AsyncProjection", "r.D3D12.AllowAsyncCompute")
DETAIL = ("r.Shadow.Virtual.Cache", "r.Shadow.Virtual.UseHZB", "r.Shadow.Virtual.DynamicHZB",
          "r.Shadow.Virtual.MaxPhysicalPages", "r.RenderThreadTimeIncludesDependentWaits")


def queries(a):
    return CHECK + (DETAIL if getattr(a, "detail", False) else ())


def read(p):
    return json.loads(p.read_text(encoding="utf-8-sig"))


def verify(root, slot, digest, signal):
    window = read(signal.with_suffix(".json"))
    if (window.get("owner") != "optimization" or window.get("pid") != os.getppid()
            or signal.parent != root / "Evidence" or window.get("child") != os.getpid()
            or window.get("outcome") != "running"):
        raise RuntimeError("Missing active optimization lease")
    folder = root / "Slots" / str(slot)
    for p in (folder / "receipt.json", root / "Evidence" / f"{slot:03}-verified.json",
              root / "Evidence" / f"{slot:03}-published.json"):
        data = read(p)
        if (data.get("id") != slot or data.get("sha") != digest or
                not data.get("map", "").endswith("/L_Windward") or
                data.get("target") != "Win64 Development"):
            raise RuntimeError("Mismatched Windward package")
    if signal.exists() or any(root.glob("lease-*")):
        raise RuntimeError("Player priority")
    return folder / "Windows/UnwrittenLands/Binaries/Win64/UnwrittenLands.exe"


def command(a, profile, log):
    frames, events, flags = PlayPlan.plan(a.route, a.pictures)
    # A finite capture and delayed normal quit allow the async writer and
    # profiler callbacks to finish before the game starts the exit sequence.
    setup = list(NATIVE)
    if getattr(a, "reel", False):
        if not a.pictures or a.route not in ("creek", "trees"):
            raise ValueError("Use a separate visual pass for the two second turn")
        events = [(f,c) for f,c in events if c != "Shot"]
        events += [(f, "Shot") for f in range(250, 310)]
        events.sort(key=lambda entry: entry[0])
    if a.policy == "dynamic-hzb":
        if not getattr(a, "detail", False):
            raise ValueError("Check shadow cache and HZB prerequisites on both arms")
        setup.append("r.Shadow.Virtual.DynamicHZB 1")
    if a.policy == "async-shadow":
        setup.append("r.Shadow.Virtual.AsyncProjection 1")
    if a.policy == "async-tsr":
        setup.append("r.TSR.AsyncCompute 3")
    if a.policy == "pool4":
        flags.append("-ForceDPCVars=r.pso.PrecompileThreadPoolSizeMax=4")
    if a.policy == "stock":
        flags.append("-MeadowStock")
    probe = getattr(a, "probe", None)
    if probe:
        if a.pictures or a.preinit or a.trace or a.route != "boot" or a.policy != "normal":
            raise ValueError("Separate the soil probes from gameplay")
        if probe not in ("verify", "verify-reuse", "cost", "cost-reuse"):
            raise ValueError("Unknown ground probe")
        flags.append("-GroundVerify" if probe.startswith("verify") else "-GroundAudit")
        if probe.endswith("-reuse"):
            if a.slot <= 94:
                raise ValueError("Need a package carrying the terrain candidate")
            flags.append("-IslandReuseShore")
    if a.trace:
        if a.route not in ("boot", "loop") or a.pictures or a.policy != "normal":
            raise ValueError("Use the short startup or first turn diagnostic only")
        if a.route == "loop":
            # Preserve the exact input and clock through the 360, then
            # release the shared device before the long return leg.
            frames = 300
            events = [(f,c) for f,c in events if f < frames-2]
        flags += ["-trace=cpu,frame,bookmark", "-statnamedevents", f"-tracefile={profile}/play.utrace"]
    if a.preinit:
        flags.append(f"-csvCaptureFrames={frames}")
    else:
        setup.append(f"CsvProfile FRAMES={frames}")
    scheduled = [(6, q) for q in queries(a)] + events + [(frames-2, "defer "*16+"quit")]
    fps = next((int(k[5:]) for k in flags if k.startswith("-fps=")), None)
    seconds = 60 if not fps else (frames+fps-1)//fps+3
    # UE 5.9 App.h:450 suppresses the mixer for -benchmark even without
    # -NoSound. Use the same fixed simulation step and mute only the final
    # Development submix for sound profiles. Never change system volume.
    audio = getattr(a, "mix", False)
    if audio:
        if probe or a.preinit or a.trace or a.policy != "normal":
            raise ValueError("Separate sound observations from other trials")
        flags = ["-UseFixedTimeStep" if f == "-benchmark" else f for f in flags]
        if a.route == "creek":
            flags.append("-CoastAudio")
    params = ["-unattended", "-MuteAudio" if audio else "-NoSound", "-nosplash", "-RenderOffscreen", "-Windowed", "-ForceRes",
              "-ResX=2560", "-ResY=1600", "-NoVSync", "-SaveToUserDir", f"-UserDir={profile}",
              f"-abslog={log}", "-csvGpuStats",
              "-csvCategories=GPUMem,PSOPrecacheCompiling,PSO,TextureStreaming,RenderThreadIdle",
              f"-seconds={seconds}",
              '-ExecCmds="' + ",".join(setup) + '"',
              '-csvExecCmds="' + ",".join(f"{t}:{cmd}" for t, cmd in scheduled) + '"']
    params.extend(flags)
    return frames, events, params


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("label")
    parser.add_argument("route", choices=PlayPlan.ROUTES)
    parser.add_argument("--pictures", action="store_true")
    parser.add_argument("--reel", action="store_true")
    parser.add_argument("--detail", action="store_true")
    parser.add_argument("--mix", action="store_true")
    parser.add_argument("--policy", choices=("normal", "async-shadow", "async-tsr", "pool4", "stock", "dynamic-hzb"),
                        default="normal")
    parser.add_argument("--probe", choices=("verify", "verify-reuse", "cost", "cost-reuse"))
    parser.add_argument("--preinit", action="store_true")
    parser.add_argument("--trace", action="store_true")
    parser.add_argument("--slot", type=int, default=93)
    parser.add_argument("--sha", default=BASE)
    a = parser.parse_args()
    if (not re.fullmatch("[A-Za-z][a-zA-Z0-9]{0,18}", a.label) or
            not re.fullmatch("[0-9a-f]{40}", a.sha) or (a.slot == 93 and a.sha != BASE)):
        parser.error("Use a new local label and immutable package identity")
    root = Path(os.environ["UNWRITTEN_REVIEW_ROOT"])
    signal = Path(os.environ["UNWRITTEN_REVIEW_YIELD"])
    for _ in range(30):
        if signal.with_suffix(".json").exists():
            break
        time.sleep(.05)
    exe = verify(root, a.slot, a.sha, signal)
    name = f"{a.slot:03}-Play{a.label}"
    profile = root / "Tests" / name
    log = root / "Evidence" / (name + ".log")
    receipt = log.with_suffix(".json")
    if any(f.exists() for f in (profile, log, receipt)):
        raise FileExistsError("Preserve previous session")
    frames, events, params = command(a, profile, log)
    if any(" " in str(p) for p in (exe, profile, log)) or len(" ".join(params)) > 16000:
        raise ValueError("Unreviewed path or excessive command length")
    battery = psutil.sensors_battery()
    record = dict(args=vars(a), version=PlayPlan.VERSION, lease=signal.with_suffix(".json").name, events=events, frames=frames,
                  available=psutil.virtual_memory().available, ac=battery.power_plugged if battery else None)
    profile.mkdir()
    record["started"] = time.time()
    start = time.perf_counter()
    with subprocess.Popen(" ".join([str(exe)] + params), creationflags=subprocess.CREATE_NO_WINDOW) as game:
        record["pid"] = game.pid
        record["exit"] = game.wait()
    record.update(elapsed=time.perf_counter()-start, yielded=signal.exists())
    text = log.read_text(encoding="utf-8", errors="replace") if log.exists() else ""
    record["csv"] = [str(p.relative_to(profile)) for p in profile.rglob("*.csv")]
    record["clean"] = bool("LogExit: Exiting." in text and
                           "GENESIS_ISLAND digest=84a44bd3" in text and
                           "GENESIS_DISCOVERY gaze=active field=ready" in text and
                           not re.search("Fatal error|Ensure condition|GENESIS_REVIEW YIELD|Failed to compile Material", text))
    with receipt.open("x", encoding="utf-8") as out:
        json.dump(record, out, indent=2)
    print(record, flush=True)
    if record["yielded"]:
        return 75
    return int(record["exit"] != 0 or not record["clean"] or len(record["csv"]) != 1)


if __name__ == "__main__":
    raise SystemExit(main())
