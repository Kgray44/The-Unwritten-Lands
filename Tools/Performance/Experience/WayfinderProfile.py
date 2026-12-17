"""B14 archive diagnostics for six menu windows or nine meter windows."""

import argparse
import json
import re
from collections import Counter
from statistics import median
from pathlib import Path

from Tools.Performance.Qualification import Capture


REQUIRED = {"-game", "-renderoffscreen", "-unattended", "-waymarktest",
            "-wayfinderreview", "-wayfinderprofile"}
BAD = re.compile(r"GENESIS_REVIEW YIELD|WAYFINDER FAIL|Assertion failed|Ensure condition failed|: Error:|"
                 r"Fatal error|out of video memory|marking job queue overflow|"
                 r"Tracing Screenshot|Screenshot (?:saved|taken)|LogScreenshot:", re.I)
TRANSITION = re.compile(r"transition=(\d) ms=(\d{1,8}\.\d{3})")
SAMPLE = re.compile(r"profile=(\d) menu=([01]) paused=0 n=180 fps=(\d{1,8}\.\d{2}) "
                    r"p50=(\d{1,8}\.\d{3}) p95=(\d{1,8}\.\d{3}) p99=(\d{1,8}\.\d{3}) "
                    r"slow=(\d{1,3}) physicalMiB=(\d{1,8}\.\d)")
PAIR = ("GPU/SlateUI", "Slate/GameThread/DrawWindows_Private", "Exclusive/GameThread/UI",
        "Exclusive/GameThread/Animation", "Exclusive/GameThread/CharacterMovement",
        "Exclusive/GameThread/Camera")
CONDITIONS = (0, 1, 2, 1, 2, 0, 2, 0, 1)
LABELS = ("off", "hidden", "chart")
AUDIT = re.compile(r"window=(\d) condition=([012]) first=(\d{1,19}) last=(\d{1,19}) "
                   r"checked=181 submitted=(\d{1,3}) faults=0 wall_us=([1-9]\d{0,10})")


def meter_summary(mode, windows):
    # Within each balanced triplet compare like statistics. Never reconstruct
    # a pooled percentile from percentiles, or treat ticker deltas as GPU time.
    groups = [dict(zip(CONDITIONS[i:i+3], windows[i:i+3])) for i in range(0, 9, 3)]
    comparisons = {}
    for left, right in ((1, 0), (2, 0), (2, 1)):
        name = LABELS[left] + "_minus_" + LABELS[right]
        comparisons[name] = {}
        for key in ("p50_ms", "p95_ms", "p99_ms", "mean_ms_approx", "over_33_3"):
            values = [round(g[left][key]-g[right][key], 4) for g in groups]
            comparisons[name][key] = dict(deltas=values, median=median(values))
    return dict(mode=mode, ticks_per_window=180, settling_ticks=45,
                conditions=[LABELS[c] for c in CONDITIONS], windows=windows,
                paired_differences=comparisons)


def profile(lines, *, require_audit=False):
    mode = transition = None
    audited = False
    receipt = None
    warnings = Counter()
    in_route = 0
    launched = ended = closed = meter = in_condition = False
    count = 6
    windows = []
    for line in lines:
        if closed and line.strip():
            raise ValueError("Data after log closure")
        if BAD.search(line):
            raise ValueError("Yield, capture or engine diagnostic in timing log")
        if ": Warning:" in line:
            label = next((k for k in ("LogEditorDataStorageUI", "LogModelContextProtocol", "LogTextureGraph")
                          if k + ": Warning:" in line), "other")
            warnings[label] += 1
            in_route += int((in_condition or transition is not None or bool(windows)) and len(windows) < count)
        if "LogInit: Command Line:" in line:
            command = line.split("LogInit: Command Line:", 1)[1]
            if launched or not REQUIRED <= set(command.lower().split()) or Capture.SHOT.search(command):
                raise ValueError("Expected one isolated offscreen profile command without screenshots")
            tokens = [s.strip('"') for s in command.lower().split()]
            switches = set(tokens)
            meter = "-wayfindermetercost" in switches
            audited = "-wayfindermeteraudit" in switches
            for flag in ("-wayfindermetercost", "-wayfindermeteraudit"):
                if [s for s in tokens if s.startswith(flag)] != ([flag] if flag in switches else []):
                    raise ValueError("Ambiguous meter selection")
            if (require_audit and not audited) or (audited and (not meter or
                    any(s.split("=")[0] in ("-deterministic", "-usefixedtimestep", "-benchmark", "-fps")
                        for s in tokens))):
                raise ValueError("Expected the isolated wall-clock meter audit")
            if switches.intersection({"-wayfindermeter", "-observatoryreview", "-pairaudit", "-frameaudit"}):
                raise ValueError("Competing profile or screenshot route")
            count = len(CONDITIONS) if meter else 6
            launched = True
        if "LogLoad: Game class is" in line:
            match = re.search(r"Game class is '(HorizonMode|WayfinderMode)'", line)
            if not launched or mode or not match:
                raise ValueError("Unexpected mode or world change")
            mode = match[1]
        if "LogExit: Exiting." in line:
            if ended or len(windows) != count or transition is not None or in_condition:
                raise ValueError("Premature or duplicate exit")
            ended = True
        if "Log file closed," in line:
            if not ended:
                raise ValueError("Closure without exit")
            closed = True
        if "GENESIS_METER" in line:
            event = line.partition("GENESIS_METER ")[2].strip()
            m = AUDIT.fullmatch(event)
            index = len(windows)
            if (not audited or ended or transition is None or not in_condition or receipt or not m
                    or index >= count or "WAYFINDER " in line):
                raise ValueError("Missing or conflicting chart submission evidence")
            i, condition, first, last, submitted, wall = map(int, m.groups())
            if (i != index or condition != CONDITIONS[i] or last != first+180
                    or submitted != (181 if condition == 2 else 0)
                    or (i and first != windows[-1]["audit"]["first"]+225)):
                raise ValueError("Invalid frame span or chart submission")
            receipt = dict(first=first, last=last, checked=181, submitted=submitted, wall_us=wall)
            continue
        if "WAYFINDER " not in line:
            continue
        if not mode or ended or len(windows) == count:
            raise ValueError("Unexpected profile event")
        event = line.partition("WAYFINDER ")[2].strip()
        if meter and not in_condition:
            if event != f"condition={CONDITIONS[len(windows)]}":
                raise ValueError("Wrong meter condition or sequence")
            in_condition = True
            continue
        if transition is None:
            m = TRANSITION.fullmatch(event)
            if not m or int(m[1]) != len(windows):
                raise ValueError("Missing or out-of-order transition")
            transition = float(m[2])
            continue
        m = SAMPLE.fullmatch(event)
        expected_menu = 0 if meter else 1 - len(windows) % 2
        if not m or int(m[1]) != len(windows) or int(m[2]) != expected_menu:
            raise ValueError("Expected ordered, unpaused windows with consistent menu state")
        fps, p50, p95, p99, slow, memory = map(float, m.groups()[2:])
        if fps <= 0 or not 0 < p50 <= p95 <= p99 or slow > 180 or memory <= 0:
            raise ValueError("Invalid window statistics")
        windows.append(dict(menu=m[2] == "1", engine_hz=fps, p50_ms=p50, p95_ms=p95,
                            p99_ms=p99, over_33_3=int(slow), physical_mib=memory,
                            transition_ms=transition))
        if meter:
            if audited:
                # Nearest microsecond in the receipt, two decimals in the Hz summary.
                if not receipt or not (180e6/(receipt["wall_us"]+.5)-.00501 <= fps
                                       <= 180e6/(receipt["wall_us"]-.5)+.00501):
                    raise ValueError("Missing audit or inconsistent wall time")
                windows[-1]["audit"] = receipt
                receipt = None
            windows[-1]["mean_ms_approx"] = 1000. / fps
            windows[-1]["condition"] = LABELS[CONDITIONS[len(windows)-1]]
            in_condition = False
        transition = None
    if not ended or not closed:
        raise ValueError("No clean exit")
    diagnostics = dict(warnings=dict(warnings), warnings_during_windows=in_route)
    if meter:
        return dict(meter_summary(mode, windows), **diagnostics, chart_submission="PASS" if audited else "NOT RUN",
                    timing="wall" if audited else "ticker", presentation="NOT RUN")
    # The arrival timer can open the first menu before the profile starts.
    deltas = [round(a["p50_ms"] - b["p50_ms"], 3) for a, b in zip(windows[::2], windows[1::2])]
    return dict(mode=mode, ticks_per_window=180, windows=windows, menu_minus_field_p50_ms=deltas,
                reopen_ms=[windows[i]["transition_ms"] for i in (2, 4)],
                close_ms=[w["transition_ms"] for w in windows[1::2]], **diagnostics)


def pair_scopes(path):
    result = Capture.audit(path)
    if "PairAudit" not in result["flags"]:
        raise ValueError("Expected a separate PairAudit capture")
    return dict(retained=result["raw_frames"] - 2 * result["trim"],
                scopes={key: result["counters"][key] for key in PAIR})


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("menu_log", type=Path)
    parser.add_argument("--require-audit", action="store_true", help="Require all nine chart submission receipts")
    parser.add_argument("--pair", type=Path, help="Separate PairAudit capture, kept apart from menu data")
    args = parser.parse_args()
    if args.menu_log.stat().st_size > 32 << 20:
        parser.error("Expected a complete menu log up to 32 MiB")
    with args.menu_log.open(encoding="utf-8-sig", errors="replace") as log:
        report = {"offscreen": profile(log, require_audit=args.require_audit)}
    if args.pair:
        report["pair_audit"] = pair_scopes(args.pair)
    print(json.dumps(report, indent=2, allow_nan=False))
