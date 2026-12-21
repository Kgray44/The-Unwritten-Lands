"""Run the real Workshop under the Core foreground lease, using an isolated profile."""
import argparse
from pathlib import Path
import re
import sys
import WorkshopWinch

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "Tools"))
import Package
import UnrealLease


CUTTER = ("cut", "cutwire", "jumper", "inspect", "grass")


def run(key, resume, dual=False, walk=False, roll=None):
    if not re.fullmatch(r"Hoist[0-9]+[A-Za-z0-9]+", key):
        raise ValueError(key)
    log = Package.LOG / (key + ".log")
    folder = Package.ROOT / "Tests" / ("BookRoute-" + key)
    if log.exists() or folder.exists():
        raise FileExistsError(key)
    if roll:
        if roll in CUTTER:
            sys.path.insert(0, str(root / "Tests/Ingenuity"))
            import Cutter169 as RollRoute
        elif roll in ("lit","live","ground","range"):
            import LitLoop as RollRoute
        else:
            import RollRoute
        events = RollRoute.route(roll)
    elif walk:
        import WalkStops
        events = WalkStops.route()
    else:
        events = WorkshopWinch.route(resume, dual)
    end = int(events.split(",")[-1].split(":")[0]) + 72
    command = [
        Package.UE / "Engine/Binaries/Win64/UnrealEditor.exe", root / "UnwrittenLands.uproject",
        "/Game/UnwrittenLands/Worlds/Maps/L_Windward", "-game", "-unattended", "-RenderOffscreen",
        "-NoSplash", "-NoSound", "-FreeGaze", "-FieldCamera", "-WaymarkTest", "-BookRoute",
        "-CoveMenuReview", "-VerdantRoam", "-WoodlandSample", "-LivingWilds", "-WorkshopReview",
        "-NoLiveCoding", "-NoP4", "-NoRestoreOpenAssets", "-NoAutoRecompile", "-Windowed",
        "-ForceRes", "-ResX=1280", "-ResY=720", "-NoIni", "-SaveToUserDir",
        "-UserDir=" + folder.as_posix(), "-abslog=" + log.as_posix(), "-Deterministic", "-fps=24",
        f"-seconds={end//24 + 4}", f"-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES={end}",
        "-csvExecCmds=" + events]
    if roll=="range":
        command.append("-FieldRangeReview")
    elif roll:
        command.append("-ExplorerSpoolProbe")
    if roll in CUTTER or roll == "live":
        command.append("-ExplorerCutterProbe")
    code = UnrealLease.run("core", key, 8 << 30, 6 << 30, list(map(str, command)))
    if code:
        raise SystemExit(code)
    text = log.read_text(errors="replace")
    if roll:
        result = RollRoute.verify(text, roll)
        label = f"field roll {roll}"
    elif walk:
        result = WalkStops.verify(text)
        label = "on-foot roller and wire installation"
    else:
        result = WorkshopWinch.verify(text, resume, dual)
        label = "observed hold, second read, return"
    expected = sum(e.endswith(" Frame") or e.endswith(" BenchFrame") for e in events.split(","))
    actual = len(list((folder / "Saved/Screenshots").rglob("ScreenShot*.png")))
    if actual != expected:
        raise ValueError(f"Captured {actual} of {expected} views")
    print("PASS", label, result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("key")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--resume", action="store_true")
    mode.add_argument("--dual", action="store_true", help="Fit both rollers, lower under power, then raise again")
    mode.add_argument("--walk", action="store_true", help="Install both limit switches and wire a post on foot")
    mode.add_argument("--roll", choices=("bundle","single","focus","reel","rewind","lit","live","ground","range", *CUTTER))
    args = parser.parse_args()
    run(args.key, args.resume, args.dual, args.walk, args.roll)
