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


def measure(profile, trial):
    with profile.open(encoding="utf-8-sig", errors="replace", newline="") as source:
        header, rows, context = capture(source)
        source.seek(0)
        report = audit(source)
        source.seek(0)
        flags = set(re.findall(r'(?<!\S)-([\w]+)', source.read().split("[HasHeaderRowAtEnd]")[-1].lower()))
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
    if not trial and any("gaze" in k.lower() and v["active"] for k, v in counters.items()):
        raise ValueError("Stock includes coordinator work")
    result = {k: report[k] for k in ("mean_hz", "low_1pct_hz", "over_33_3_ms", "over_50_ms",
                                     "elapsed_s", "times_ms", "gauges")}
    result["local_counters"] = counters
    return (context, flags-{"freegaze"}), result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stock", type=Path)
    parser.add_argument("trial", type=Path)
    args = parser.parse_args()
    left, stock = measure(args.stock, False)
    right, trial = measure(args.trial, True)
    if left != right:
        raise ValueError("Different engine, device or route options")
    print(json.dumps(dict(stock=stock, trial=trial), indent=2, allow_nan=False))
