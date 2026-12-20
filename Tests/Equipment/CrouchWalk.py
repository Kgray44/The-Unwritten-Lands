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


def approach(tap):
    # Use the same real beam, but arrive running and lower near the leading edge.
    if not 163 <= tap <= 170:
        raise ValueError(tap)
    steps = {80: "Genesis.BookRoute LowStart", 144: "Genesis.BookRoute LowLine",
             153: "Input.+key LeftShift", 155: "Input.+key W", tap: "Input.+key C",
             tap+8: "Input.-key C", 205: "Input.-key LeftShift", 211: "Input.+key C",
             214: "Input.-key C", 245: "Input.-key W", 263: "Shot"}
    for i in range(150, 264):
        steps.setdefault(i, "Genesis.BookRoute Low"+str(i))
    return dict(sorted(steps.items()))


def verify_approach(text, tap):
    rows = {int(d["i"]): d for d in (
        {k: float(v) for k,v in re.findall(r"(\w+)=([-\d.]+)",line.split("LOW_SAMPLE ",1)[1])}
        for line in text.splitlines() if "LOW_SAMPLE " in line)}
    assert set(rows) == {i for i,c in approach(tap).items() if c.startswith("Genesis.BookRoute Low") and c[-1].isdigit()}
    assert all(d["ground"] and abs(d["dt"]-1/24)<.001 for d in rows.values())
    assert max(d["speed"] for i,d in rows.items() if i<tap and not d["down"]) > 400
    assert all(not d["down"] for i,d in rows.items() if i<tap)
    first = next(i for i,d in rows.items() if d["down"])
    assert tap < first <= tap+2 and rows[first]["x"] > 145, rows[first]
    under = [d for d in rows.values() if d["roof"]>0]
    assert len(under) >= 30 and all(abs(d["roof"]-150)<.1 and d["down"] and
                                   abs(d["half"]-68)<.15 and d["head"]<149 for d in under)
    assert any(d["want"]==0 for d in under) and rows[262]["x"]>550 and not rows[262]["down"]
    return dict(low_start=rows[first]["x"], low_head=rows[first]["head"],
                roof_samples=len(under), peak_head=max(d["head"] for d in under), exit_x=rows[262]["x"])


def run(key, woods, tap=None):
    if not re.fullmatch(r"(?:Beam|WoodLow)\d+[A-Za-z0-9]+", key):
        raise ValueError(key)
    log = Package.LOG / (key + ".log")
    folder = Package.ROOT / "Tests" / ("BookRoute-" + key)
    if log.exists() or folder.exists():
        raise FileExistsError(key)
    events = approach(tap) if tap else forest() if woods else EmbodimentLow.route()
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
    print(verify_approach(text, tap) if tap else verify_forest(text) if woods else EmbodimentLow.verify(text))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("key")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--woods", action="store_true")
    group.add_argument("--approach", type=int, choices=range(163,171))
    args = parser.parse_args()
    run(args.key, args.woods, args.approach)
