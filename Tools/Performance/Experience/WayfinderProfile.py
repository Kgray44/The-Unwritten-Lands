"""B14 archive diagnostics. Read Wayfinder's six windows without pooling percentiles."""

import argparse
import json
import re
from pathlib import Path

from Tools.Performance.Qualification import Capture


REQUIRED = {"-game", "-renderoffscreen", "-unattended", "-waymarktest",
            "-wayfinderreview", "-wayfinderprofile"}
BAD = re.compile(r"GENESIS_REVIEW YIELD|WAYFINDER FAIL|Assertion failed|Ensure condition failed|"
                 r"Fatal error|out of video memory|marking job queue overflow|"
                 r"Tracing Screenshot|Screenshot (?:saved|taken)|LogScreenshot:", re.I)
TRANSITION = re.compile(r"transition=(\d) ms=(\d{1,8}\.\d{3})")
SAMPLE = re.compile(r"profile=(\d) menu=([01]) paused=0 n=180 fps=(\d{1,8}\.\d{2}) "
                    r"p50=(\d{1,8}\.\d{3}) p95=(\d{1,8}\.\d{3}) p99=(\d{1,8}\.\d{3}) "
                    r"slow=(\d{1,3}) physicalMiB=(\d{1,8}\.\d)")
PAIR = ("GPU/SlateUI", "Slate/GameThread/DrawWindows_Private", "Exclusive/GameThread/UI",
        "Exclusive/GameThread/Animation", "Exclusive/GameThread/CharacterMovement",
        "Exclusive/GameThread/Camera")


def profile(lines):
    mode = transition = None
    launched = ended = False
    windows = []
    for line in lines:
        if BAD.search(line):
            raise ValueError("Yield, capture or engine diagnostic in timing log")
        if "LogInit: Command Line:" in line:
            command = line.split("LogInit: Command Line:", 1)[1]
            if launched or not REQUIRED <= set(command.lower().split()) or Capture.SHOT.search(command):
                raise ValueError("Expected one isolated offscreen profile command without screenshots")
            launched = True
        if "LogLoad: Game class is" in line:
            match = re.search(r"Game class is '(HorizonMode|WayfinderMode)'", line)
            if not launched or mode or not match:
                raise ValueError("Unexpected mode or world change")
            mode = match[1]
        if "LogExit: Exiting." in line:
            if ended or len(windows) != 6 or transition is not None:
                raise ValueError("Premature or duplicate exit")
            ended = True
        if "WAYFINDER " not in line:
            continue
        if not mode or ended or len(windows) == 6:
            raise ValueError("Unexpected profile event")
        event = line.partition("WAYFINDER ")[2].strip()
        if transition is None:
            m = TRANSITION.fullmatch(event)
            if not m or int(m[1]) != len(windows):
                raise ValueError("Missing or out-of-order transition")
            transition = float(m[2])
            continue
        m = SAMPLE.fullmatch(event)
        if not m or int(m[1]) != len(windows) or int(m[2]) != 1 - len(windows) % 2:
            raise ValueError("Expected six ordered unpaused menu and field windows")
        fps, median, p95, p99, slow, memory = map(float, m.groups()[2:])
        if fps <= 0 or not 0 < median <= p95 <= p99 or slow > 180 or memory <= 0:
            raise ValueError("Invalid window statistics")
        windows.append(dict(menu=m[2] == "1", engine_hz=fps, p50_ms=median, p95_ms=p95,
                            p99_ms=p99, over_33_3=int(slow), physical_mib=memory,
                            transition_ms=transition))
        transition = None
    if not ended:
        raise ValueError("No clean exit")
    # The arrival timer can open the first menu before the profile starts.
    deltas = [round(a["p50_ms"] - b["p50_ms"], 3) for a, b in zip(windows[::2], windows[1::2])]
    return dict(mode=mode, ticks_per_window=180, windows=windows, menu_minus_field_p50_ms=deltas,
                reopen_ms=[windows[i]["transition_ms"] for i in (2, 4)],
                close_ms=[w["transition_ms"] for w in windows[1::2]])


def pair_scopes(path):
    result = Capture.audit(path)
    if "PairAudit" not in result["flags"]:
        raise ValueError("Expected a separate PairAudit capture")
    return dict(retained=result["raw_frames"] - 2 * result["trim"],
                scopes={key: result["counters"][key] for key in PAIR})


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("menu_log", type=Path)
    parser.add_argument("--pair", type=Path, help="Separate PairAudit capture, kept apart from menu data")
    args = parser.parse_args()
    if args.menu_log.stat().st_size > 32 << 20:
        parser.error("Expected a complete menu log up to 32 MiB")
    with args.menu_log.open(encoding="utf-8-sig", errors="replace") as log:
        report = {"offscreen": profile(log)}
    if args.pair:
        report["pair_audit"] = pair_scopes(args.pair)
    print(json.dumps(report, indent=2, allow_nan=False))
