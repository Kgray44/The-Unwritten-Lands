"""Summarize one completed ULMotion CSV locally. Only fixed keys and numbers leave the reader."""
import argparse
import csv
import io
import json
import math
from pathlib import Path
import re
import sys

if not __package__:
    sys.path.insert(0, str(Path(__file__).resolve().parents[4]))
from Tools import FrameAudit


MAX_BYTES = 8 * 1024 * 1024
COUNTERS = (
    "TickCalls", "SprayTicks", "EmitterCalls", "SprayBursts", "SprayCreates",
    "SprayUpdates", "SprayWrittenQuads", "SpraySubmittedQuads", "FootfallCalls",
    "FootfallInRange", "FootfallEmitted", "RainCalls", "RainCreates", "RainUpdates",
    "RainWrittenQuads", "RainSubmittedQuads",
)
# UE 5.9 FCsvStatSeries prefixes timers with the thread. COUNTS/ is a different series.
SCOPES = {
    "UL_SpindriftTick": "TickCalls", "UL_Spray": "SprayTicks", "UL_SprayEmit": "EmitterCalls",
    "UL_SprayInitialize": "SprayCreates", "UL_SprayCreate": "SprayCreates",
    "UL_SprayPrepare": "SprayUpdates", "UL_SprayUpdate": "SprayUpdates",
    "UL_Footfall": "FootfallCalls", "UL_FootfallEmit": "FootfallInRange",
    "UL_Rainfall": "RainCalls", "UL_RainInitialize": "RainCreates",
    "UL_RainPrepare": "RainSubmissions", "UL_RainRebuild": "RainCreates",
    "UL_RainCreate": "RainCreates", "UL_RainUpdate": "RainUpdates",
}
COLUMNS = {"ULMotion/" + k: k for k in COUNTERS}
COLUMNS.update({"ULMotion/GameThread/" + k: k for k in SCOPES})
SHOTS = re.compile(r"(?i)(?:-\w*shots?\b|\b(?:highresshot|screenshots?|shot)\b)")


def check(valid):
    if not valid:
        raise ValueError("Incomplete or inconsistent motion capture")


def validate(values):
    # All components in a process accumulate into the same frame. Missing sites
    # contribute nothing to these bounds but must stay unmeasured in the output.
    c = dict.fromkeys(COUNTERS, 0)
    c.update(values)
    ticks = c["SprayTicks"]
    check(ticks <= c["TickCalls"] and c["EmitterCalls"] <= ticks)
    check(c["SprayBursts"] <= 42 * c["EmitterCalls"])
    check(c["FootfallInRange"] <= c["FootfallCalls"])
    check(c["FootfallEmitted"] <= 52 * c["FootfallInRange"])
    check(c["SprayCreates"] <= c["SprayUpdates"] <= ticks)
    check(not c["SprayBursts"] or c["SprayUpdates"])
    check(c["SprayWrittenQuads"] <= c["SpraySubmittedQuads"] == 640 * c["SprayUpdates"])
    rain = c["RainCreates"] + c["RainUpdates"]
    c["RainSubmissions"] = rain
    check(rain <= c["RainCalls"] <= ticks)
    check(c["RainWrittenQuads"] <= c["RainSubmittedQuads"])
    check(64 * rain <= c["RainSubmittedQuads"] <= 7648 * rain)
    check(all(not values.get(timer) or c[parent] for timer, parent in SCOPES.items()))
    for activity, field in ((rain, "RainWrittenQuads"), (c["SprayUpdates"], "SprayWrittenQuads"),
                            (c["EmitterCalls"], "SprayBursts"), (c["FootfallInRange"], "FootfallEmitted")):
        check(not activity or field in values)


def audit(text, trim=5):
    check(len(text) <= MAX_BYTES and text.count(",") <= 2_000_000)
    check(text.count("\n") + text.count("\r") <= 24_100 and "\0" not in text)
    stream = io.StringIO(text, newline="")
    header, rows, _ = FrameAudit.capture(stream)
    check(not stream.read().strip() and 0 <= 2 * trim < len(rows) <= 12_000)
    # FrameAudit filters command-line flags. Check this probe's opt-in and
    # screenshot exclusions locally without copying any metadata to the report.
    trailer = text.rstrip().splitlines()[-1]
    fields, marker, command = trailer.lower().partition("[commandline],")
    check(marker and command.strip() and not SHOTS.search(command))
    check("[csvmaxfilebytesreached]," not in fields or "[csvmaxfilebytesreached],0," in fields)
    columns = {}
    for i, name in enumerate(header):
        if name.startswith("ULMotion/"):
            check(name in COLUMNS and COLUMNS[name] not in columns)
            columns[COLUMNS[name]] = i
    if columns:
        check(re.search(r'(^|[\s"])-motiontrace(?=$|[\s"])', command))
        check("TickCalls" in columns or "FootfallCalls" in columns)
    frame_time = header.index("FrameTime")
    series = {key: [] for key in columns}
    width = frame_time + 1
    for index, row in enumerate(rows):
        check(width <= len(row) <= len(header) and not SHOTS.search(row[0]))
        width = len(row)
        elapsed = float(row[frame_time])
        check(math.isfinite(elapsed) and elapsed > 0)
        values = {}
        for key, col in columns.items():
            if col >= len(row):  # CSV columns can appear late.
                continue
            raw = row[col]
            if key in COUNTERS:
                check(re.fullmatch(r"[0-9]{1,10}", raw) and int(raw) <= 2**31 - 1)
                values[key] = int(raw)
            else:
                values[key] = float(raw)
                check(0 <= values[key] <= 2**31 - 1)
            if trim <= index < len(rows) - trim:
                series[key].append(values[key])
        validate(values)
    counts = {}
    for key in COUNTERS:
        samples = series.get(key)
        if samples:
            counts[key] = dict(total=sum(samples), positive_frames=sum(x > 0 for x in samples),
                               column_frames=len(samples))
    # A reported zero can be a placeholder or a rounded duration. Never use
    # zero timings for percentiles or infer operation counts from timer samples.
    timers = {key: FrameAudit.summary(x for x in series[key] if x > 0)
              for key in SCOPES if key in series}
    active = any(c["total"] for c in counts.values())
    return dict(status="OBSERVED" if active else "NOT RUN", frames=len(rows) - 2 * trim,
                trim_each_end=trim, process_counters=counts if active else {},
                positive_game_thread_ms=timers if active else {})


def read(path, trim=5):
    with Path(path).open("rb") as stream:
        data = stream.read(MAX_BYTES + 1)
    check(len(data) <= MAX_BYTES)
    return audit(data.decode("utf-8-sig"), trim)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    parser.add_argument("--trim", type=int, default=5, help="frames removed from each end (default 5)")
    args = parser.parse_args()
    try:
        result = read(args.profile, args.trim)
    except (OSError, ValueError, csv.Error):
        parser.error("Invalid, oversized, incomplete, screenshot or inconsistent motion capture")
    print(json.dumps(result, allow_nan=False, sort_keys=True, indent=2))


if __name__ == "__main__":
    main()
