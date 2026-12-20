"""Exercise the original Embodiment clearance course and a solo Wildwood camera walk."""
import argparse
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(root / part) for part in
                ("Tools", "Source/UnwrittenLands/Character/Tests", "Tests/Radiance")]
import EmbodimentLow
import ForestLight
import Package
import UnrealLease


def forest():
    # Stop at the same Wildwood location as the lighting comparison.
    route = {int(k): v for k, v in (event.split(":", 1) for event in ForestLight.route(False).split(","))
             if int(k) <= 1218 and v != "Shot"}
    for t, key in ((1242, "C"), (1266, "V"), (1290, "B"), (1320, "RightMouseButton"),
                   (1356, "C"), (1388, "RightMouseButton"), (1412, "B"), (1442, "V")):
        route[t] = "Input.+key " + key
        route[t+2] = "Input.-key " + key
    for t in (1001, *range(1004, 1016), 1236, 1248, 1260, 1285, 1314, 1348, 1362, 1384, 1436, 1462):
        assert t not in route
        route[t] = "Shot"
    return dict(sorted(route.items()))


def verify_forest(data):
    if "UPLANDS digest=845b1ddb " not in data:
        raise ValueError("Wrong world")
    hosts = {int(f): (int(first), int(kit)) for f, first, kit in
             re.findall(r"MOTION_HOST f=(\d+) .*? first=(\d+) kit=(\d+) ", data)}
    # FieldKit::Phase. Being equipped at the hip does not prove a raised view.
    for frame, first, phase in ((1236, 1, 0), (1260, 1, 0), (1285, 0, 0),
                                (1314, 0, 2), (1348, 0, 4), (1384, 0, 4),
                                (1436, 0, 0), (1462, 1, 0)):
        state = hosts[frame]
        if state != (first, phase):
            raise ValueError((frame, state))
    eyes = {int(f): float(z) for f,z in re.findall(r"RAD_LENS f=(\d+) eye=[^,]+,[^,]+,([-\d.]+) ",data)}
    high, low = eyes[1225], eyes[1249]
    if not 30 < high-low < 68:
        raise ValueError(("first-person height change",high,low))
    return dict(drop_cm=high-low, states=len(hosts))


def run(key, woods):
    if not re.fullmatch(r"(?:Beam|WoodLow)\d+[A-Za-z0-9]+", key):
        raise ValueError(key)
    log = Package.LOG / (key + ".log")
    folder = Package.ROOT / "Tests" / ("BookRoute-" + key)
    if log.exists() or folder.exists():
        raise FileExistsError(key)
    events = forest() if woods else EmbodimentLow.route()
    last = max(events)+24
    flags = (["-CoveMenuReview","-VerdantRoam","-LivingWilds","-RadianceReview","-RadianceClarity",
              "-RadianceField"] if woods else ["-CrouchReview"])
    command = [Package.UE / "Engine/Binaries/Win64/UnrealEditor.exe", root / "UnwrittenLands.uproject",
               "/Game/UnwrittenLands/Worlds/Maps/L_Windward", "-game", "-unattended", "-RenderOffscreen",
               "-NoSplash", "-NoSound", "-FreeGaze", "-FieldCamera", "-WaymarkTest", "-BookRoute", *flags,
               "-NoLiveCoding", "-NoP4", "-NoRestoreOpenAssets", "-NoAutoRecompile", "-Windowed",
               "-ForceRes", "-ResX=1600", "-ResY=900", "-NoIni", "-SaveToUserDir",
               "-UserDir="+folder.as_posix(), "-abslog="+log.as_posix(), "-Deterministic", "-fps=24",
               f"-seconds={last//24+3}", f"-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES={last}",
               "-csvExecCmds="+",".join(f"{f}:{event}" for f, event in events.items())]
    code = UnrealLease.run("core", key, 8 << 30, 6 << 30, list(map(str,command)))
    if code:
        raise SystemExit(code)
    text = log.read_text(errors="replace")
    if "LogExit: Exiting" not in text or re.search(r"Ensure condition failed|Fatal error|: Error:",text):
        raise RuntimeError(log)
    if len(list((folder/"Saved/Screenshots").rglob("ScreenShot*.png"))) != list(events.values()).count("Shot"):
        raise RuntimeError("Missing stills")
    print(verify_forest(text) if woods else EmbodimentLow.verify(text))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("key")
    parser.add_argument("--woods", action="store_true")
    args = parser.parse_args()
    run(args.key, args.woods)
