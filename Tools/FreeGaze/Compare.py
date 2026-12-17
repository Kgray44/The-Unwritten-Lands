"""Compare two completed unmodified Windward sprint captures. Print no command lines."""
import argparse
import json
import math
import re
import sys
from pathlib import Path
from statistics import fmean

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from FrameAudit import audit, capture, summary


def check_log(log, trial):
    text = log.read_text(encoding="utf-8", errors="replace")
    entries = re.findall(r"GAZE_SPRINT (viewport=\d+x\d+ tuning=\([^\r\n]+\))", text)
    if len(entries) != 2 or len(set(entries)) != 1:
        raise ValueError("Missing or unstable viewport or render settings")
    stops = re.findall(r"GENESIS_STOP elapsed_s=[\d.]+ x_cm=([\d.]+) peak_vx=([\d.]+)", text)
    if len(stops)!=1 or not 755 < float(stops[0][1]) < 765 or "GENESIS_PIE PASS" not in text:
        raise ValueError("Incomplete or different movement route")
    if ("-FreeGaze" in text) != trial or any(problem in text for problem in (
            "LogPython: Error:", "Ensure condition failed", "GENESIS_PIE FAIL", "Tracing Screenshot")):
        raise ValueError("Invalid log for camera profile")
    digests = re.findall(r"GENESIS_ISLAND digest=(\w+)", text)
    if not digests:
        raise ValueError("No world identity from PIE")
    return (entries[0], digests[-1]), float(stops[0][0])


def measure(profile, trial):
    with profile.open(encoding="utf-8-sig", errors="replace", newline="") as source:
        header, rows, context = capture(source)
        source.seek(0)
        report = audit(source)
        source.seek(0)
        command = source.read().split("[HasHeaderRowAtEnd]")[-1].lower()
        flags = set(re.findall(r'(?<!\S)-([\w]+)', command))
        keys = re.findall(r'(?<!\S)-(\w+)=("[^"]*"|[^\s,]+)', command)
        arguments = [(k,v) for k,v in keys if k not in {"abslog", "modelcontextprotocolport"}]
    if ("freegaze" in flags) != trial:
        raise ValueError("Incorrect camera arm for this profile")
    if not {"shorewalk", "frameaudit", "balancedroute", "csvgpustats"} <= flags:
        raise ValueError("Wrong sprint route")
    if flags.intersection({"coastshots", "gazefilm", "benchmark", "deterministic", "faceshots"}):
        raise ValueError("Do not mix shot or fixed-step evidence with throughput")
    rows = rows[5:-5]
    counters = {}
    for i, name in enumerate(header):
        if not re.search(r"gaze|wandererpose|explorerpose|bootcontact|wanderercloth", name, re.I):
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
    result["local_counters"] = counters
    return (context, flags-{"freegaze"}, sorted(arguments)), result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stock", type=Path)
    parser.add_argument("trial", type=Path)
    parser.add_argument("stock_log", type=Path)
    parser.add_argument("trial_log", type=Path)
    args = parser.parse_args()
    baseline, x0 = check_log(args.stock_log, False)
    candidate, x1 = check_log(args.trial_log, True)
    if baseline != candidate or abs(x0-x1)>80.:
        raise ValueError("Mismatched PIE world, viewport, settings or route")
    left, stock = measure(args.stock, False)
    right, trial = measure(args.trial, True)
    if left != right:
        raise ValueError("Different engine, device or route options")
    print(json.dumps(dict(stock=stock, trial=trial), indent=2, allow_nan=False))
