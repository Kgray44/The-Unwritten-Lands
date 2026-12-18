"""Summarize a completed Unreal -FleckCost CsvProfile without running Unreal.

    python -B Tools/Confluence/FoamCost.py "Saved/Profiling/CSV/Profile(...).csv"

FootSurvey.FoamCost settles the camera before starting the capture. Check the
route log for the lens, wetness and completion. Trimming only removes capture
boundaries. Positive scope timings are inclusive game-thread observations.
Total begins after source refresh. Submit covers mesh creation/update, not GPU
work. Counters include profiling overhead. Legs counts surviving leg flecks.
Repeat counts consecutive same-face probes. Hits records actual cache reuse.
"""

import argparse
import csv
import json
import math
from pathlib import Path
import sys

if __package__ and "." in __package__:
    from .. import FrameAudit
else:
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    try:
        import FrameAudit
    finally:
        sys.path.pop(0)


SCOPES = ("StreamFoamTotal", "StreamFoamTransport", "StreamFoamSubmit")
COUNTERS = ("StreamFoamProbes", "StreamFoamRepeat", "StreamFoamLegs", "StreamFoamHits")
FLAGS = ("FleckCost", "FleckFaceCache", "MeasureOutlet", "HideLegFoam", "CheckFleckWater",
         "StreamFoamAudit", "FootSurvey", "Deterministic", "benchmark", "fps")


def stats(samples):
    """Samples are (zero-based raw frame index, value). Nearest rank throughout."""
    if not samples:
        return None
    values = sorted(value for _, value in samples)
    n = len(values)
    result = {f"p{p}": values[(p*n-1)//100] for p in (50, 95, 99)}
    peak, maximum = max(samples, key=lambda item: item[1])
    return dict(n=n, mean=math.fsum(values)/n, **result,
                maximum=maximum, peak_frame_index=peak)


def audit(stream, trim=5):
    """Return JSON-safe aggregates. Never copy raw command lines into a report."""
    flags = []

    def lines():
        for line in stream:
            if line.startswith("[HasHeaderRowAtEnd]"):
                trailer = next(csv.reader([line]))
                for i, key in enumerate(trailer[:-1]):
                    if key.lower() == "[csvmaxfilebytesreached]" and trailer[i+1] == "1":
                        raise ValueError("Capture reached its file limit")
                    if key.lower() == "[commandline]":
                        args = {s.strip('"').lower().split("=", 1)[0]
                                for s in ",".join(trailer[i+1:]).split()}
                        flags.extend(f for f in FLAGS if "-" + f.lower() in args)
                        break
            yield line

    header, rows, context = FrameAudit.capture(lines())
    context["flags"].extend(flags)
    n = len(rows)
    if trim < 0 or 2*trim >= n:
        raise ValueError("Insufficient frames for requested trim")
    window = range(trim, n-trim)
    if any(len(row) > len(header) for row in rows):
        raise ValueError("More cells than final columns")

    def column(name, indices, count=False):
        keys = (name, "GameThread/" + name) if name.startswith("StreamFoam") else (name,)
        matches = [i for i, title in enumerate(header) if title in keys]
        if len(matches) > 1:
            raise ValueError(f"Ambiguous column {name}")
        data = {}
        if matches:
            index = matches[0]
            for i in indices:
                if index >= len(rows[i]) or not rows[i][index].strip():
                    continue
                value = float(rows[i][index])
                if not math.isfinite(value) or value < 0 or (count and not value.is_integer()):
                    raise ValueError(f"Invalid {name} at frame {i}")
                data[i] = int(value) if count else value
        return data

    frames = column("FrameTime", range(n))
    if any(frames.get(i, 0) <= 0 for i in window):
        raise ValueError("Incomplete FrameTime in measurement window")
    raw_complete = len(frames) == n and all(frames.values())
    times = {}
    active = set()
    # UE may fill unrecorded timing scopes with zero. Never infer a zero cost.
    for name in ("FrameTime", "GameThreadTime", "RenderThreadTime", "GPUTime", *SCOPES):
        timings = frames if name == "FrameTime" else column(name, window)
        samples = [(i, timings[i]) for i in window if i in timings and timings[i] > 0]
        times[name] = stats(samples)
        if name == "StreamFoamTotal":
            active = {i for i, _ in samples}

    # These are whole-device observations in editor, not allocations attributable
    # to a single pass. Use the same frame window even when no foam is visible.
    memory = {}
    for name in ("LocalUsedMB", "LocalBudgetMB"):
        readings = column("GPUMem/" + name, window)
        memory[name] = stats([(i, v) for i, v in readings.items() if v > 0])

    # Custom counters are emitted together under -FleckCost on the
    # active path, even with no leg flecks. Blank or absent cells stay unknown.
    counts = {name: column(name, sorted(active), True) for name in COUNTERS}
    probes, repeats = counts["StreamFoamProbes"], counts["StreamFoamRepeat"]
    paired = probes.keys() & repeats.keys()
    if any(repeats[i] > probes[i] for i in paired):
        raise ValueError("More repeats than probes on a paired frame")
    denominator = sum(probes[i] for i in paired)
    hits = counts["StreamFoamHits"]
    observed = probes.keys() & hits.keys()
    if any(hits[i] > probes[i] for i in observed):
        raise ValueError("More hits than probes on a paired frame")
    attempts = sum(probes[i] for i in observed)
    return {
        "context": context, "raw_frames": n, "trim_each_end": trim,
        "raw_elapsed_s": math.fsum(frames.values())/1000 if raw_complete else None,
        "window_frames": len(window), "elapsed_s": math.fsum(frames[i] for i in window)/1000,
        "positive_scope_times_ms": times,
        "gpu_memory_mb": memory,
        "counts_on_active_frames": {name: stats(list(data.items())) for name, data in counts.items()},
        "paired_frames": len(paired),
        "cache_frames": len(observed),
        "hit_fraction": sum(hits[i] for i in observed)/attempts if attempts else None,
        "repeat_fraction": sum(repeats[i] for i in paired)/denominator if denominator else None,
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    parser.add_argument("--trim", type=int, default=5, help="frames to discard at each boundary")
    args = parser.parse_args()
    try:
        with args.profile.open(encoding="utf-8-sig", errors="replace", newline="") as source:
            print(json.dumps(audit(source, args.trim), indent=2, allow_nan=False))
    except (ValueError, OSError, csv.Error) as exc:
        parser.error(str(exc))
