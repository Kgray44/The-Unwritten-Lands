"""Read one completed Unreal CsvProfile sprint. No engine or third-party imports.

Run dedicated PIE with -ShoreWalk -FrameAudit -csvGpuStats -csvCategories=GPUMem.
Keep the map, route flags, editor viewport, render settings, cap and background
load matched. Omit -CoastShots. Check GENESIS_STOP and GENESIS_PIE in each log.
    python -B Tools/FrameAudit.py "Saved/Profiling/CSV/Profile(...).csv"

Timings include editor work. GPU scopes may overlap. Missing counters remain
unmeasured. The system resolution metadata does not give PIE render resolution.
Keep raw profiles local as their metadata includes user and command-line data.
"""

import argparse
import csv
import json
import math
from pathlib import Path
from statistics import median


TIMES = ("FrameTime", "GameThreadTime", "RenderThreadTime", "RHIThreadTime", "GPUTime")
GAUGES = ("PhysicalUsedMB", "GPUMem/LocalUsedMB", "GPUMem/LocalBudgetMB",
          "RHI/DrawCalls", "RHI/PrimitivesDrawn", "DynamicResolutionPercentage")
CONTEXT = ("engineversion", "config", "deviceprofile", "gpu", "gpudriver", "rhiname",
           "rhifeaturelevel", "systemresolution.resx", "systemresolution.resy")
FLAGS = ("ShoreWalk", "FrameAudit", "csvGpuStats", "SunsetTest", "InspectTest",
         "BalancedRoute", "OriginalGrid", "OpticsTrial",
         "GroveTest", "SwellTest", "CoastAudio", "CoastShots", "QualityTest",
         "FirTrial", "SecondCoast", "WindTest", "CloudTrial", "NeedleTrial", "CoastShadow",
         "PairAudit", "PairedWind", "WindOverrides", "ClearTrial", "OpaqueTrial",
         "CloudBudget", "NoCloudShadow", "PairBalanced", "KeepPIEQuality", "ExpectBalanced",
         "CloudMips", "CloudShadowPulse",
         "MarramTrial", "GroundTrial", "DuneFloor", "LookDown", "GoldenTrial",
         "FiveFaces", "FaceRoute", "FaceAudit", "FaceShots", "FaceSequence", "PairedFace", "FaceControls",
         "MoonRoute", "PairedMoon", "MoonShadows", "MoonGlint", "MoonClouds", "GustDisplay",
         "RainRoute", "RainTrial", "WetRoute", "WetTrial", "DrySurfaces", "RainAudit", "RainSmallMesh", "RainSky",
         "WaterBeadAudit", "HideWaterBeads", "VerifyWaterBounds", "OutletSprayAudit", "HideOutletSpray", "HardFoamJoin",
         "HardRainJoin", "RingSweep", "StepReview", "StepBurst", "HideStepSpray", "ClassicWalker",
         "VerifyFPS", "VerifyBoots", "SettlePair", "ExplorerLegacyHair", "WalkTiming",
         "WindMotion", "GaleTrial", "NoAir", "OriginalWind", "WindDial", "NoSpray", "NoFlutter",
         "WildTrial", "GustProbe", "CrossTrial", "CrossMid", "WaterBurst",
         "CreekReview", "WakeReview", "WakeProfile", "WadeTest", "WadeBoots", "CreekPair", "SortedBed",
         "OutletCost", "OutletFaces", "CoarseOutlet", "CompareJet",
         "MeadowPulse", "SteadyMeadow", "ReverseMeadow")


def capture(stream):
    # UE may append columns while streaming. Only the second header has every
    # column, and a missing final header means the capture is incomplete.
    reader = csv.reader(stream)
    first = next(reader, [])
    if first[:1] != ["EVENTS"]:
        raise ValueError("Expected Unreal CsvProfile header")
    frames = []
    for row in reader:
        if row[:1] == ["EVENTS"]:
            header = row
            break
        if row:
            frames.append(row)
    else:
        raise ValueError("Missing final header")
    if header[:len(first)] != first or header.count("FrameTime") != 1:
        raise ValueError("Inconsistent columns or missing FrameTime")
    trailer = next(reader, [])
    if trailer[:2] != ["[HasHeaderRowAtEnd]", "1"]:
        raise ValueError("Incomplete profiler metadata")
    # UE writes raw metadata, including commas in device strings and the
    # final command line. Avoid losing flag alignment or exposing raw paths.
    metadata = {}
    for i, key in enumerate(trailer):
        if key.lower() == "[commandline]":
            metadata["commandline"] = ",".join(trailer[i+1:])
            break
        if key.startswith("[") and key.endswith("]") and i+1 < len(trailer):
            metadata[key[1:-1].lower()] = trailer[i+1]
    context = {key: metadata.get(key) for key in CONTEXT}
    command = {s.strip('"') for s in metadata.get("commandline", "").lower().split()}
    context["flags"] = [f for f in FLAGS if "-" + f.lower() in command]
    return header, frames, context


def summary(values):
    ordered = sorted(values)
    n = len(ordered)
    if not n:
        return None
    return dict(n=n, median=median(ordered), p95=ordered[(95*n-1)//100],
                p99=ordered[(99*n-1)//100], maximum=ordered[-1])


def audit(stream, trim=5):
    header, frames, context = capture(stream)
    if trim < 0 or len(frames) <= 2*trim:
        raise ValueError("Insufficient frames for requested trim")
    window = frames[trim:len(frames)-trim]
    if any(k in context["flags"] for k in ("CoastShots","FaceShots")):
        raise ValueError("Repeat without -CoastShots for timing")

    def samples(key, rows=window):
        if key not in header:
            return []
        index = header.index(key)
        result = []
        for row in rows:
            if index < len(row) and row[index]:
                value = float(row[index])
                if not math.isfinite(value) or value < 0:
                    raise ValueError(f"Invalid counter {key}")
                # UE fills absent stats with zero. Report observed counts.
                if value > 0:
                    result.append(value)
        return result

    frame = samples("FrameTime")
    if len(frame) != len(window):
        raise ValueError("Incomplete FrameTime in measurement window")
    n = len(frame)
    slowest = (n+99)//100
    elapsed = sum(frame)
    # Match route segments by elapsed time even when frame counts differ.
    thirds = [[], [], []]
    start = 0.
    for row, dt in zip(window, frame):
        thirds[min(2, int(3*start/elapsed))].append(row)
        start += dt
    return {
        "context": context, "raw_frames": len(frames), "trim_each_end": trim,
        "elapsed_s": elapsed / 1000, "mean_hz": 1000*n/elapsed,
        "low_1pct_hz": 1000*slowest/sum(sorted(frame)[-slowest:]),
        "over_33_3_ms": sum(t > 33.3 for t in frame),
        "over_50_ms": sum(t > 50 for t in frame),
        "peak_frame_index": trim + frame.index(max(frame)),
        "times_ms": {key: summary(samples(key)) for key in TIMES},
        "gauges": {key: summary(samples(key)) for key in GAUGES},
        "thirds": [{key: summary(samples(key, rows)) for key in
                    ("FrameTime", "GPUTime", "GameThreadTime", "RHI/PrimitivesDrawn", "RHI/DrawCalls")}
                   for rows in thirds],
        "active_gpu_passes_ms": {key: summary(samples(key)) for key in header
                                 if key.startswith("GPU/") and
                                 any(s in key.lower() for s in ("water", "shadow", "basepass", "reflection", "cloud"))},
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    parser.add_argument("--trim", type=int, default=5,
                        help="discard this many frames at each capture boundary")
    args = parser.parse_args()
    try:
        with args.profile.open(encoding="utf-8-sig", errors="replace", newline="") as source:
            print(json.dumps(audit(source, args.trim), indent=2, allow_nan=False))
    except (ValueError, OSError, csv.Error) as exc:
        parser.error(str(exc))
