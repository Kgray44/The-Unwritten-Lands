"""Offline O06 observations on a closed, untraced, settled Wren Host pair."""
import argparse
import csv
import json
import math
from pathlib import Path
import re

from Tools import FrameAudit
from Tools.Performance.Atmosphere import Opening
from Tools.Performance.Observatory import Outlier, StartWindow
from . import ReplayBudget as Budget


def require(ok):
    if not ok:
        raise ValueError("Incomplete or inconsistent settled release")


def measure(header, rows, opening):
    """Compare identity and pressure labels on exactly the same retained rows."""
    require(header[:1] == ["EVENTS"] and header.count("EVENTS") == 1)
    require(not any(re.search(r"cmd:\s*trace\b", row[0], re.I) for row in rows))
    release = Outlier.measure(header, rows, opening)
    marker, wind = release["release_raw"], release["wind_raw"]
    phase = opening["phases"]["released"]
    require((marker, wind) == (phase["begin_raw"], phase["end_exclusive"]))
    require(5 <= marker < wind <= len(rows)-5)

    gauge = (Budget.USED, Budget.BUDGET)
    require(all(header.count(k) <= 1 for k in gauge))
    indices = [header.index(k) if k in header else None for k in gauge]
    time = header.index("FrameTime")
    policy = Budget.LocalPressure()
    stamps = {}
    bands = {}
    elapsed = 0.
    # One history from the first retained row. Do not reset it at each marker.
    for i in range(5, len(rows)-5):
        row = rows[i]
        dt = float(row[time])
        require(math.isfinite(dt) and 0 < dt < 1e9)
        elapsed += dt
        used, budget = (Budget.field(row, j) for j in indices)
        bands[i] = Budget.instantaneous(policy, used, budget)
        level = policy.sample(elapsed/1000, used, budget)
        pct = 100 * used/budget if used and budget else None
        stamps[i] = (dt, level, pct)
    require(math.isclose(elapsed, opening["whole"]["pacing"]["elapsed_s"]*1000))

    def summarize(a, b):
        samples = [stamps[i] for i in range(a, b)]
        valid = [pct for _, _, pct in samples if pct is not None]
        levels = ("normal", "warning", "critical", "unknown")
        counts = {key: sum(level == key for _, level, _ in samples) for key in levels}
        # A warning-only rule is distinguishable from unknown-data holds.
        slow = {key: sum(level == key and dt > 33.3 for dt, level, _ in samples)
                for key in levels}
        # A held critical row can have a warning or even a normal reading.
        # Missing values are a separate category even during recovery.
        direct = {key: sum(bands[i] == key for i in range(a, b)) for key in levels}
        direct_slow = {key: sum(bands[i] == key and stamps[i][0] > 33.3 for i in range(a, b))
                       for key in levels}
        held_only = [i for i in range(a, b) if stamps[i][1] == "critical" and
                     bands[i] in ("warning", "normal")]
        require(len(held_only)+direct["critical"] == counts["critical"])
        peak = max(range(a, b), key=lambda i: stamps[i][0])
        return dict(begin_raw=a, end_exclusive=b, identity_rows=b-a,
                    identity_ms=math.fsum(dt for dt, _, _ in samples),
                    known=len(valid), minimum_pct=min(valid, default=None),
                    maximum_pct=max(valid, default=None), advisory_rows=counts,
                    gauge_rows=direct, gauge_over_33_3_ms=direct_slow,
                    held_only_critical=len(held_only),
                    held_only_critical_over_33_3_ms=sum(stamps[i][0] > 33.3 for i in held_only),
                    peak_gauge=bands[peak],
                    warning_or_critical_rows=counts["warning"]+counts["critical"],
                    over_33_3_ms=slow, peak_raw=peak, peak_ms=stamps[peak][0],
                    peak_level=stamps[peak][1], peak_pct=stamps[peak][2])

    cuts = [5, marker, wind, opening["anchors"][3][0], len(rows)-5]
    require(all(a < b for a, b in zip(cuts, cuts[1:])))
    phases = {name: summarize(a, b) for name, a, b in zip(Opening.LABELS, cuts, cuts[1:])}
    return dict(status="OBSERVED" if any(pct is not None for _, _, pct in stamps.values()) else "NOT RUN",
                **StartWindow.aligned(opening, len(rows), summarize),
                warning=policy.warning, critical=policy.critical, raw=len(rows),
                retained=summarize(5, len(rows)-5), marker=summarize(marker, marker+1),
                released=phases["released"], phases=phases,
                after_release=summarize(release["begin_raw"], release["end_exclusive"]))


def read(log, profile):
    def stamp(path):
        s = path.stat()
        return s.st_dev, s.st_ino, s.st_size, s.st_mtime_ns

    before = stamp(log), stamp(profile)
    require(before[0][2] <= 64 << 20 and before[1][2] <= 32 << 20)
    with log.open(encoding="utf-8-sig", errors="replace") as source:
        if any(re.search(r"GENESIS_PAIR_TRACE|-PairTrace|Cmd:\s*Trace\b", line, re.I)
               for line in source):
            raise ValueError("Trace diagnostics are excluded")
    # Opening binds both commands, route, private CSV ID, settled callbacks,
    # event sequence and close. Reopen only for the same late-header projection.
    opening = Opening.check(log, profile, wren=True, settled=True)
    require(opening["recipe"] == 5 and opening["raw"] <= 3000)
    require(before == (stamp(log), stamp(profile)))
    with profile.open(encoding="utf-8-sig", newline="") as source:
        header, rows, _ = FrameAudit.capture(source)
    require(before == (stamp(log), stamp(profile)))
    return measure(header, rows, opening)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("profile", type=Path)
    args = cli.parse_args()
    try:
        print(json.dumps(read(args.log, args.profile), allow_nan=False, indent=2))
    except (OSError, ValueError, IndexError, KeyError, OverflowError, ZeroDivisionError, csv.Error):
        cli.error("Expected one matching, closed, untraced settled Host pair")
