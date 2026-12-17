"""Replay a closed PIE capture against the existing advisory GPU budget policy."""
import argparse
import csv
import json
import math
from pathlib import Path

from Tools.Performance.Qualification import Capture, Pair, Wake
from .Pressure import LocalPressure

USED, BUDGET = "GPUMem/LocalUsedMB", "GPUMem/LocalBudgetMB"


def field(row, index):
    if index is None or index >= len(row) or not row[index]:
        return None
    v = float(row[index])
    if not math.isfinite(v) or v < 0 or v >= 2**44:
        raise ValueError("Invalid RHI gauge")
    # RHIStats.cpp emits these two float gauges in MiB. A zero in an
    # active renderer can be the CSV placeholder. Do not infer recovery.
    return round(v * 1048576) or None


def instantaneous(policy, used, budget):
    """Classify this recorded gauge pair alone, without advancing recovery."""
    if used is None or budget is None:
        return "unknown"
    fraction = used / budget
    return ("critical" if fraction >= policy.critical else
            "warning" if fraction >= policy.warning else "normal")


def replay(header, rows, trim=5, **settings):
    if trim < 0 or len(rows) <= 2*trim or header.count("FrameTime") != 1:
        raise ValueError("Missing timing interval")
    if any(header.count(k) > 1 for k in (USED, BUDGET)):
        raise ValueError("Ambiguous GPU values")
    time = header.index("FrameTime")
    used, budget = [header.index(k) if k in header else None for k in (USED, BUDGET)]
    policy = LocalPressure(**settings)
    levels = ("normal", "warning", "critical", "unknown")
    raw = {key: 0 for key in levels}
    held = raw.copy()
    total = {key: 0. for key in levels}
    latch = total.copy()
    peak_pct = peak_raw = first_critical_raw = None
    streak = longest = elapsed = 0.
    spans = 0
    for i in range(trim, len(rows)-trim):
        row = rows[i]
        ms = float(row[time])
        if not math.isfinite(ms) or not 0 < ms < 1e9:
            raise ValueError("Invalid interval")
        elapsed += ms
        u, b = field(row, used), field(row, budget)
        band = instantaneous(policy, u, b)
        if band != "unknown":
            fraction = u / b
            if peak_pct is None or fraction*100 > peak_pct:
                peak_pct, peak_raw = fraction*100, i
        if band == "critical":
            if not streak:
                spans += 1
            if first_critical_raw is None:
                first_critical_raw = i
            streak += ms
            longest = max(streak, longest)
        else:
            streak = 0.
        level = policy.sample(elapsed/1000, u, b)
        raw[band] += 1
        total[band] += ms
        held[level] += 1
        latch[level] += ms
    return dict(status="OBSERVED" if peak_raw is not None else "NOT RUN",
                retained=len(rows)-2*trim, trim_each=trim, interval_ms=elapsed,
                policy=dict(warning=policy.warning, critical=policy.critical,
                            margin=policy.margin, recovery_s=policy.recovery_s),
                peak_pct=peak_pct, peak_raw=peak_raw, first_critical_raw=first_critical_raw,
                critical_runs=spans, longest_critical_ms=longest,
                sampled_frames=raw, sampled_ms=total, advisory_frames=held, advisory_ms=latch)


def analyze(route, log, profile, **settings):
    if route == "pair":
        identifier, _ = Pair.evidence(log)
    elif route == "wake":
        Wake.check(log, profile)
        identifier = Wake.evidence(log)[0]
    else:
        raise ValueError("Unknown route")
    header, rows, flags = Capture.read_csv(profile, expected_id=identifier)
    if route == "pair" and "PairAudit" not in flags:
        raise ValueError("Missing paired capture")
    return dict(route=route, **replay(header, rows, **settings))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("route", choices=("pair", "wake"))
    cli.add_argument("log", type=Path)
    cli.add_argument("profile", type=Path)
    cli.add_argument("--warning", type=float, default=.75)
    cli.add_argument("--critical", type=float, default=.90)
    cli.add_argument("--margin", type=float, default=.05)
    cli.add_argument("--recovery-s", type=float, default=10.)
    try:
        print(json.dumps(analyze(**vars(cli.parse_args())), allow_nan=False, indent=2))
    except (ValueError, IndexError, OSError, csv.Error, OverflowError):
        cli.error("Invalid policy, closed route log or bounded CSV")
