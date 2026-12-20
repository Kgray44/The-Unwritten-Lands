"""Run a single isolated Wildwood lighting arm through Core's Unreal lease."""
import argparse
from pathlib import Path
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools"))
import Package
import UnrealLease

ARMS = {
    "A": [], "B": ["-RadianceShafts"], "C": ["-RadianceCloudShadow"],
    "D": ["-RadianceShafts", "-RadianceCloudShadow"],
    "E": ["-RadianceShafts", "-RadianceCloudShadow", "-RadianceGold", "-RadianceShoulder", "-RadianceAir"],
    "Default": [], "Off": ["-NoRadianceForest"],
}
STILLS = (792, 873, 940, 1027, 1090, 1132, 1195, 1240, 1288, 1340, 1388, 1440, 1490)


def route(realtime):
    # Same Cove menu and normal keyboard bindings as RQ01. Leave the
    # default view intact first, then select the player's Golden Coast.
    events = {f: "Genesis.BookRoute Down" for f in (205, 215, 252, 254, 256, 259, 262, 264, 265)}
    events.update({f: "Genesis.BookRoute Enter" for f in (250, 410, 528)})
    events.update({581: "Input.+key Two", 584: "Input.-key Two"})
    if realtime:
        events[1398] = "Quit"
    else:
        events.update({f: "Shot" for f in STILLS})
        events.update({951: "Input.+key W", 1002: "Input.+key V", 1003: "Input.-key V",
                       1218: "Input.-key W", 1312: "Genesis.BookRoute ForestLight",
                       1400: "Genesis.BookRoute Across"})
    return ",".join(f"{k}:{v}" for k, v in sorted(events.items()))


def run(key, arm, realtime, ev=None):
    if not re.fullmatch(r"ForestLight[0-9]+[A-Za-z0-9]+", key):
        raise ValueError(key)
    log = Package.LOG / (key + ".log")
    folder = Package.ROOT / "Tests" / ("BookRoute-" + key)
    if log.exists() or folder.exists():
        raise FileExistsError(key)
    cmd = [Package.UE / "Engine/Binaries/Win64/UnrealEditor.exe",
           Path("UnwrittenLands.uproject").resolve(), "/Game/UnwrittenLands/Worlds/Maps/L_Windward",
           "-game", "-unattended", "-RenderOffscreen", "-NoSplash", "-NoSound", "-FreeGaze",
           "-FieldCamera", "-WaymarkTest", "-BookRoute", "-CoveMenuReview", "-VerdantRoam",
           "-LivingWilds", "-NoLiveCoding", "-NoP4", "-NoRestoreOpenAssets", "-NoAutoRecompile",
           "-Windowed", "-ForceRes", "-ResX=1600", "-ResY=900", "-NoIni", "-SaveToUserDir",
           "-UserDir=" + folder.as_posix(), "-abslog=" + log.as_posix(), *ARMS[arm]]
    if realtime:
        cmd.extend(["-csvGpuStats", "-csvCategories=GPUMem"])
    else:
        cmd.extend(["-Deterministic", "-fps=24", "-seconds=66", "-RadianceReview",
                    "-RadianceClarity", "-RadianceField", "-ZephyrAudit", "-ZephyrSight", "-RadianceLightStart=1320",
                    "-RadianceLightCount=48"])
    cmd.extend([f"-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES={1300 if realtime else 1536}",
                "-csvExecCmds=" + route(realtime)])
    if ev is not None:
        if realtime or not -10 <= ev <= 16:
            raise ValueError(ev)
        cmd.extend(["-RadianceCloudEdit", f"-RadianceCloudEV={ev}"])
    code = UnrealLease.run("core", key, 8 << 30, 6 << 30, list(map(str, cmd)))
    if code:
        raise SystemExit(code)
    data = log.read_text(errors="replace")
    if ("LogExit: Exiting" not in data or "UPLANDS digest=845b1ddb " not in data or
            re.search(r"Ensure condition failed|Fatal error|: Error:", data)):
        raise RuntimeError("Check runtime, world and exit in " + str(log))
    if not realtime:
        shots = list((folder / "Saved/Screenshots").rglob("ScreenShot*.png"))
        if len(shots) != len(STILLS) or "RAD_FIELD" not in data or "RAD_VIEW" not in data:
            raise RuntimeError("Missing evidence for " + key)
        for tag in ("RAD_SUN", "RAD_FIELD", "RAD_FOG", "RAD_CLOUD", "RAD_VIEW"):
            print(re.findall(tag + r" .*", data)[-1])
    print("Closed", key)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("key")
    p.add_argument("arm", choices=ARMS)
    p.add_argument("--realtime", action="store_true")
    p.add_argument("--ev", type=float)
    args = p.parse_args()
    run(args.key, args.arm, args.realtime, args.ev)
