"""Compare two completed unmodified Windward sprint or Tempo captures. Print no command lines."""
import argparse
import csv
import json
import math
import re
import sys
from pathlib import Path
from statistics import fmean

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from FrameAudit import TIMES, GAUGES, audit, capture, summary

# Retain separate pose and wardrobe scopes. Some nest, so never sum them.
LOCAL = re.compile(r"^(?:.*/)?(?:gaze\w+|wanderer(?:pose|soles|seat|fingers|cloth|hair|hiddenhair|tunic|guides|display|shade|exposure)|explorerpose|bootcontact)$", re.I)


def session(text, tempo=False):
    ids = re.findall(r"Capture started\. CSV ID:\s*([0-9a-fA-F-]+)", text)
    ends = re.findall(r'CSVEvent "Cmd: CsvProfile STOP" \[Frame (\d+)\]', text)
    sizes = re.findall(r"LogCsvProfiler: Display:\s+Frames : (\d+)", text)
    if len(ids)!=1 or len(ends)!=1 or len(sizes)!=1 or int(ends[0])+1!=int(sizes[0]):
        raise ValueError("Missing, incomplete or repeated CSV session")
    marker = r"GAZE_TEMPO PASS x_cm=" if tempo else r"GENESIS_PIE PASS shore [^\r\n]*grounded=True captures=False "
    if len(re.findall(marker, text))!=1:
        raise ValueError("Require one successful screenshot-free route")
    return ids[0].lower(), int(sizes[0])


def check_capture(source, record):
    footer = []

    def lines():
        for line in source:
            if line.startswith("[HasHeaderRowAtEnd]"):
                footer.extend(next(csv.reader([line])))
            yield line

    stream = lines()
    header, rows, context = capture(stream)
    uid, count = record
    if count!=len(rows) or any(line.strip() for line in stream):
        raise ValueError("Profile size mismatch or trailing data")
    # Some UE 5.9 captures repeat unused DrawCall columns (O03).
    observed = [k.lower() for k in header if k in ("EVENTS", *TIMES, *GAUGES) or LOCAL.search(k)]
    if len(set(observed))!=len(observed) or any(len(row)>len(header) for row in rows):
        raise ValueError("Duplicate or missing profile columns")
    keys = [k.lower() for k in footer]
    for key in ("[csvid]", "[csvmaxfilebytesreached]", "[commandline]"):
        if keys.count(key)!=1 or keys.index(key)+1>=len(keys):
            raise ValueError("Incomplete CSV metadata")
    command = keys.index("[commandline]")
    for key, value in (("[csvid]", uid), ("[csvmaxfilebytesreached]", "0")):
        index = keys.index(key)+1
        if index>=command or keys[index]!=value:
            raise ValueError("Profile is truncated or belongs to a different run")
    return header, rows, context, ",".join(keys[command+1:])


def check_log(log, trial, tempo=False):
    text = log.read_text(encoding="utf-8", errors="replace")
    profiles = re.findall(r"GAZE_PROFILE trial=(\d+) defaults=(\d+)", text)
    if profiles != [(str(int(trial)), "1")]:
        raise ValueError("Require one PIE player with default preferences for the intended camera")
    prefix = "GAZE_TEMPO" if tempo else "GAZE_SPRINT"
    entries = re.findall(prefix+r" (viewport=\d+x\d+ tuning=\([^\r\n]+\))", text)
    if len(entries) != 2 or len(set(entries)) != 1:
        raise ValueError("Missing or unstable viewport or render settings")
    pattern = (r"GAZE_TEMPO PASS x_cm=([\d.]+) y_cm=([\d.]+) peak_vx=([\d.]+) "
               r"walk=[\d.]+ strafe=[\d.]+ switches=8 close=4 " if tempo else
               r"GENESIS_STOP elapsed_s=[\d.]+ x_cm=([\d.]+) peak_vx=([\d.]+)")
    stops = re.findall(pattern, text)
    if len(stops)!=1 or not 755 < float(stops[0][-1]) < 765:
        raise ValueError("Incomplete or different movement route")
    if ("-FreeGaze" in text) != trial or any(problem in text for problem in (
            "LogPython: Error:", "Ensure condition failed", "GENESIS_PIE FAIL", "GAZE_TEMPO FAIL", "Tracing Screenshot")):
        raise ValueError("Invalid log for camera profile")
    digests = re.findall(r"GENESIS_ISLAND digest=(\w+)", text)
    if not digests:
        raise ValueError("No world identity from PIE")
    return (entries[0], digests[-1]), tuple(map(float, stops[0][:-1])), session(text, tempo)


def resolve_work(header, rows):
    # GazeSweep and GazePresentation are disjoint scopes inside GazeResolve
    # on the game thread during steady, single-pawn routes. CSV timestamps
    # are rounded. Report a residual only for complete per-frame accounting.
    def series(suffix, optional=False):
        matches = [i for i,k in enumerate(header) if k.lower().split("/")[-1]==suffix]
        if not matches and optional:
            return [0.]*len(rows)
        if len(matches)!=1:
            raise ValueError("Missing or ambiguous "+suffix)
        i = matches[0]
        return [float(r[i]) if len(r)>i and r[i] else 0. for r in rows]

    calls = series("gazecalls")
    if not all(x==1. for x in calls):
        raise ValueError("Expected exactly one local camera resolve per measured frame")
    total = series("gazeresolve")
    sweep = series("gazesweep")
    present = series("gazepresentation",optional=True)
    rest = [r-s-p for r,s,p in zip(total,sweep,present)]
    # A negative residual greater than the rounding limit means that the
    # scopes cannot be separated on this capture. Keep the measured scopes.
    if any(x < -.002 for x in rest):
        return None
    rest = [max(0., x) for x in rest]
    return dict(mean=fmean(rest), **summary(rest))


def check_game_scopes(header, rows):
    # Check both arms. GazeCalls detects missing updates in the trial,
    # but the stock profile can also contain an empty game-thread row.
    scopes = [i for i,k in enumerate(header) if k.lower().startswith("gamethread/")]
    if not scopes:
        raise ValueError("No game-thread scopes in the measured window")
    missing = [n for n,row in enumerate(rows)
               if not any(i<len(row) and float(row[i] or 0)>0 for i in scopes)]
    if missing:
        raise ValueError(f"Empty game-thread scopes in {len(missing)} rows, first window index {missing[0]}")


def measure(profile, trial, record, tempo=False):
    with profile.open(encoding="utf-8-sig", errors="replace", newline="") as source:
        header, rows, context, command = check_capture(source, record)
        source.seek(0)
        report = audit(source)
        flags = set(re.findall(r'(?<!\S)-([\w]+)', command))
        keys = re.findall(r'(?<!\S)-(\w+)=("[^"]*"|[^\s,]+)', command)
        arguments = [(k,v) for k,v in keys if k not in {"abslog", "modelcontextprotocolport"}]
    if ("freegaze" in flags) != trial:
        raise ValueError("Incorrect camera arm for this profile")
    route = {"gazetempo"} if tempo else {"shorewalk", "frameaudit", "balancedroute"}
    if not route | {"csvgpustats"} <= flags or ("gazetempo" in flags) != tempo or ("shorewalk" in flags) == tempo:
        raise ValueError("Wrong movement route")
    if flags.intersection({"coastshots", "gazefilm", "benchmark", "deterministic", "faceshots"}):
        raise ValueError("Do not mix shot or fixed-step evidence with throughput")
    rows = rows[5:-5]
    check_game_scopes(header, rows)
    counters = {}
    for i, name in enumerate(header):
        if not LOCAL.search(name):
            continue
        values = [float(row[i]) if len(row)>i and row[i] else 0. for row in rows]
        if any(x < 0 or not math.isfinite(x) for x in values):
            raise ValueError("Invalid counter")
        counters[name] = dict(mean=fmean(values), active=sum(x>0 for x in values), **summary(values))
    if trial and not any(k.lower().endswith("gazeresolve") and v["active"] for k, v in counters.items()):
        raise ValueError("Missing active coordinator")
    if trial and not any(k.lower().endswith("gazecalls") and v["active"]==len(rows)
                         for k, v in counters.items()):
        raise ValueError("Coordinator absent for part of the measured window")
    if not trial and any("gaze" in k.lower() and v["active"] for k, v in counters.items()):
        raise ValueError("Stock includes coordinator work")
    result = {k: report[k] for k in ("mean_hz", "low_1pct_hz", "over_33_3_ms", "over_50_ms",
                                     "elapsed_s", "times_ms", "gauges")}
    if trial:
        result["resolve_excluding_sweep_and_presentation_ms"] = resolve_work(header,rows)
    result["local_counters"] = counters
    return (context, flags-{"freegaze"}, sorted(arguments)), result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stock", type=Path)
    parser.add_argument("trial", type=Path)
    parser.add_argument("stock_log", type=Path)
    parser.add_argument("trial_log", type=Path)
    parser.add_argument("--tempo", action="store_true", help="Use the fitted walk, sprint, strafe and V route")
    args = parser.parse_args()
    baseline, x0, log0 = check_log(args.stock_log, False, args.tempo)
    candidate, x1, log1 = check_log(args.trial_log, True, args.tempo)
    if log0[0]==log1[0] or baseline != candidate or math.dist(x0, x1)>80.:
        raise ValueError("Mismatched PIE world, viewport, settings or route")
    left, stock = measure(args.stock, False, log0, args.tempo)
    right, trial = measure(args.trial, True, log1, args.tempo)
    if left != right:
        raise ValueError("Different engine, device or route options")
    print(json.dumps(dict(stock=stock, trial=trial), indent=2, allow_nan=False))
