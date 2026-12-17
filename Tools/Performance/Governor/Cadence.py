"""Sensitivity to the initial sampling phase on existing GPUMem rows.

This quantizes requests to the next observed frame and schedules from
that actual row. No catch-up burst, interpolation, worker latency or claim
that an independent DXGI query would return a synchronized value.
"""
import argparse
from bisect import bisect_left
import csv
import json
from pathlib import Path

from Tools.Performance.Qualification import Capture, Pair, Wake
from . import ReplayBudget as reference


def sweep(header, rows, trim=5):
    if len(rows) > 20000 or header.count(reference.USED) != 1 or header.count(reference.BUDGET) != 1:
        raise ValueError("Need an unambiguous bounded GPUMem profile")
    base = reference.replay(header, rows, trim=trim)
    dt, used, budget = (header.index(k) for k in ("FrameTime", reference.USED, reference.BUDGET))
    stamps, fractions = [], []
    elapsed = 0
    # Integer 100 ns units preserve UE's four-decimal millisecond values.
    for row in rows[trim:len(rows)-trim]:
        ticks = round(float(row[dt]) * 10000)
        if ticks <= 0:
            raise ValueError("Insufficient frame-time precision")
        elapsed += ticks
        stamps.append(elapsed)
        u, b = reference.field(row, used), reference.field(row, budget)
        fractions.append(None if not u or not b else u/b)
    summaries = []
    for period_ms in (1000, 250, 100, 50):
        period = period_ms*10000
        peaks, invalid, counts = [], [], []
        for phase in range(100):
            deadline = stamps[0] + period*phase//100
            peak, blank, attempts = None, 0, 0
            i = 0
            while True:
                i = bisect_left(stamps, deadline, lo=i)
                if i == len(stamps):
                    break
                value = fractions[i]
                attempts += 1
                if value is not None:
                    peak = value if peak is None else max(peak, value)
                else:
                    blank += 1
                deadline = stamps[i] + period
                i += 1
            counts.append(attempts)
            invalid.append(blank)
            if peak is not None:
                peaks.append(peak)
        summaries.append(dict(period_ms=period_ms, phases=100, with_data=len(peaks),
                              any_warning=sum(v >= .75 for v in peaks),
                              any_critical=sum(v >= .90 for v in peaks),
                              min_attempts=min(counts), max_attempts=max(counts),
                              missing_attempts=sum(invalid), attempts=sum(counts),
                              worst_underread_pp=(base["peak_pct"]-100*min(peaks)) if peaks else None))
    return dict(reference=base, phase_sweep=summaries)


def analyze(route, log, profile):
    if route == "pair":
        uid, _ = Pair.evidence(log)
    elif route == "wake":
        Wake.check(log, profile)
        uid = Wake.evidence(log)[0]
    else:
        raise ValueError("Unsupported route")
    header, rows, flags = Capture.read_csv(profile, expected_id=uid)
    if route == "pair" and "PairAudit" not in flags:
        raise ValueError("Missing paired capture flag")
    return sweep(header, rows)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("route", choices=("pair", "wake"))
    parser.add_argument("log", type=Path)
    parser.add_argument("profile", type=Path)
    try:
        print(json.dumps(analyze(**vars(parser.parse_args())), allow_nan=False, indent=2))
    except (ValueError, OSError, csv.Error, IndexError, OverflowError):
        parser.error("Invalid or incomplete GPUMem evidence")
