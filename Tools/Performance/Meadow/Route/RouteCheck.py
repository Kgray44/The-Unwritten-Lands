"""Verify the B05 route markers in one closed log. This cannot qualify timing."""
import argparse
import json
import math
from pathlib import Path

from Tools.Performance.Meadow.Audit.MeadowAudit import ISSUE, SHOT
from Tools.Performance.Meadow.Route.MeadowRoute import PREFIX, RECIPE, check_leg, require


def check(lines):
    start = None
    passed = exited = closed = False
    legs = samples = ground = work = warnings = 0
    peak_drift = peak_error = 0.
    for line in lines:
        require(not closed or not line.strip(), "data after log closure")
        require(not (SHOT.search(line) or ISSUE.search(line) or "GENESIS_REVIEW YIELD" in line or
                     "GENESIS_MEADOW_WORK_LIMIT" in line or "GENESIS_PAIR " in line), "contaminated run")
        warnings += ": Warning:" in line
        work += "GENESIS_MEADOW_WORK tick=" in line
        if "LogExit: Exiting." in line:
            require(passed and not exited, "incomplete route or duplicate exit")
            exited = True
        if "Log file closed," in line:
            require(exited, "missing exit")
            closed = True
        if PREFIX not in line:
            continue
        record = line.partition(PREFIX)[2].strip()
        require(not passed, "event after completion")
        if record.startswith("START "):
            require(start is None, "duplicate route")
            start = json.loads(record[6:])
            require(tuple(start["recipe"]) == RECIPE and start["speed"] == 760 and
                    math.isfinite(start["time"]) and math.hypot(start["x"], start["y"]) <= 5, "identity")
            previous = start["x"]
        elif record.startswith("LEG "):
            require(start is not None and legs < 10, "unexpected leg")
            row = json.loads(record[4:])
            check_leg(row, legs, previous)
            previous = row["x"]
            peak_drift = max(peak_drift, row["max_y"])
            peak_error = max(peak_error, row["max_error"])
            samples += row["samples"]
            ground += row["ground"]
            legs += 1
        else:
            require(record == "PASS" and legs == 10, "missing leg or route failure")
            passed = True
    require(closed and passed, "missing completion")
    return dict(legs=legs, seconds=row["t"], peak_lateral_cm=peak_drift, ground_samples=ground,
                samples=samples, peak_foot_error_cm=peak_error, end_x_cm=previous,
                observed_work_markers=work, warnings=warnings)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    try:
        require(args.log.stat().st_size <= 64 << 20, "log too large")
        with args.log.open(encoding="utf-8-sig", errors="replace") as stream:
            print(json.dumps(check(stream), allow_nan=False))
    except (OSError, ValueError, KeyError, TypeError, OverflowError):
        parser.error("Route log unavailable, invalid, contaminated or incomplete")
