"""Offline warning and hold replay for closed PlayEvidence captures.

Only the Python API accepts reviewed local context, opt-in and cosmetic bounds.
No CVar, tier, world or file writes. No claim of display FPS or CPU utilization.
"""
import argparse
from collections import Counter
import csv
from dataclasses import asdict
import hashlib
import io
import json
import math
from pathlib import Path
from statistics import median

from Tools import FrameAudit
from Tools.Performance.Governor.Pressure import LocalPressure
from Tools.Performance.Qualification import FrameTails, PlayEvidence, PlayPlan
from .Adaptive import Advisor, PROTECT, Tier, positive

THREADS = ("GameThreadTime", "RenderThreadTime", "RHIThreadTime")
RT_MODE = "r.RenderThreadTimeIncludesDependentWaits"
LOCAL = ("GPUMem/LocalUsedMB", "GPUMem/LocalBudgetMB")
STREAM = ("TextureStreaming/PendingStreamInData", "TextureStreaming/DesiredDataLoadedPercent",
          "LevelStreaming/NumLevelsLoading", "LevelStreaming/NumLevelsPendingPurge")
COMPILE = ("PSO/PSOMisses", "PSO/PSOComputeMisses", "PSOPrecacheCompiling/PSOPrecompileQueueLength")
COST = {"shadows": "GPU/ShadowDepths", "clouds": "GPU/VolumetricCloud",
        "cloud_shadows": "GPU/VolumetricCloudShadow", "fog": "GPU/Fog",
        "reflections": "GPU/LumenReflections", "water_detail": "GPU/SingleLayerWater"}
KEYS = (*THREADS, "GPUTime", "MemoryFreeMB", *LOCAL, *STREAM, *COMPILE, *COST.values())


def _rows(data, evidence):
    # Summaries do not preserve coincident samples. Reuse the exact verified
    # CSV bytes and late-header reader rather than combining independent p95s.
    if hashlib.sha256(data).hexdigest() != evidence["trace_sha"]:
        raise ValueError("Changed capture")
    with FrameTails._CSV_LOCK:
        previous = csv.field_size_limit(1 << 20)
        try:
            header, rows, _ = FrameAudit.capture(io.StringIO(data.decode("utf-8-sig"), newline=""))
        finally:
            csv.field_size_limit(previous)
    if any(header.count(k) > 1 for k in KEYS):
        raise ValueError("Ambiguous counters")
    cols = {k: header.index(k) for k in KEYS if k in header}
    frames = evidence["timing"]["frame_ms"]
    clock = header.index("FrameTime")
    if [FrameTails._sample(r, clock, "FrameTime") for r in rows] != frames:
        raise ValueError("Mismatched capture clock")
    return [{k: FrameTails._sample(row, i, k) for k, i in cols.items()} for row in rows]


def _motion(before, after):
    # Per-sample, not a simulated velocity. Benchmark game time differs from
    # capture time. Protect jumps, rotation and roll even between scheduled keys.
    for p in (before, after):
        if (len(p) != 9 or not all(map(math.isfinite, p)) or
                any(not .98 < math.hypot(*v) < 1.02 for v in (p[3:6], p[6:]))):
            return "unknown_view"
    if math.dist(before[:3], after[:3]) >= 35:
        return "view_jump"
    for j in (3, 6):
        a, b = before[j:j+3], after[j:j+3]
        if sum(x*y for x, y in zip(a, b)) < math.cos(math.radians(2)) * math.hypot(*a) * math.hypot(*b):
            return "view_turn"


def _nonnegative(x):
    return type(x) in (float, int) and math.isfinite(x) and x >= 0


def _bytes(mib):
    return round(mib * (1 << 20)) if _nonnegative(mib) and mib < (1 << 44) else None


def analyze(evidence, rows, *, opted_in=False, contexts=(), controls=None):
    """Use one process-local pressure history. Counters can lag by several frames."""
    trace, eye = evidence["timing"], evidence["eye"]
    frames, active = trace["frame_ms"], trace["active"]
    first, stop = active["begin_raw"], active["end_exclusive"]
    total, events, flags = PlayPlan.plan(evidence["route"])
    if not (len(rows) == len(eye) == len(frames) == total == trace["raw_frames"]
            and 0 < first < stop <= total and all(map(positive, frames))):
        raise ValueError("Missing or inconsistent active window")
    fixed = "-benchmark" in flags
    holds = []
    # UE 5.9 LaunchEngineLoop.cpp 1527-34 publishes GT, RT, RHI and GPU.
    # UnrealClient.cpp 1845 and SlateRHIRenderer.cpp 1370-1405 already remove
    # tracked waits. Never subtract overlapping EventWait or RT idle again.
    # RT can include dependent waits. Constructor defaults are not readback.
    verified = evidence["controls"].get(RT_MODE) == "0"
    if not verified:
        holds.append("unverified_render_wait_mode")
    if evidence["checks"]["issues"] or evidence["ac"] is not True or evidence["policy"] != "normal":
        holds.append("untrusted_route_or_power")
    if fixed:
        holds.append("fixed_benchmark")
    contexts = frozenset(contexts or ())
    if (opted_in is not True or not contexts or not contexts <= PROTECT.keys()
            or not controls or not controls.keys() <= COST.keys()
            or not all(isinstance(v, Tier) for v in controls.values())
            or all(v.locked for v in controls.values())):
        holds.append("no_opt_in_or_approved_context")

    pressure, advisor = LocalPressure(), Advisor(trace["target_hz"])
    counts, memory, keys = Counter(), Counter(), set()
    commands = iter(events)
    event = next(commands, None)
    now, settle, clean, peak = 0., 0., 0, None
    suggestions = []
    for i in range(first, stop):
        row, ms = rows[i], frames[i]
        now += ms / 1000
        reasons = set()
        while event and event[0]-1 <= i:
            cmd = event[1].split()
            if len(cmd) > 1 and cmd[1] in ("LeftShift", "MouseX", "V"):
                if cmd[0] == "Input.+key":
                    keys.add(cmd[1])
                else:
                    keys.discard(cmd[1])
            event = next(commands, None)
        motion = _motion(eye[i-1], eye[i])
        if motion:
            reasons.add(motion)
        if keys:
            reasons.add("sprint_turn_or_camera_switch")
        if ms > 50 or ms > 2 * median(frames[max(0, i-15):i]):
            reasons.add("long_or_outlier_interval")
        if not all(_nonnegative(row.get(k)) for k in (*STREAM, *COMPILE)):
            reasons.add("missing_stream_or_compile")
        else:
            pending, loaded, loading, purging = (row[k] for k in STREAM)
            # StreamingManagerTexture.cpp 1990-2002 reports required pool,
            # pending MiB and loaded percent. StreamingPool is not a budget.
            if pending or loading or purging or not 99.99 <= loaded <= 100.01:
                reasons.add("streaming")
            if any(row[k] for k in COMPILE):
                reasons.add("pso_activity")
        used, budget = (_bytes(row.get(k)) for k in LOCAL)
        level = pressure.sample(now, used or None, budget)
        memory[level] += 1
        if level != "normal":
            reasons.add("local_memory_or_unknown")
        if used and budget:
            peak = max(peak or 0., used / budget)
        # Conservative replay guard in MiB, not a host admission rule.
        if not positive(row.get("MemoryFreeMB")) or row["MemoryFreeMB"] < 2048:
            reasons.add("low_or_unknown_free_ram")

        gpu = row.get("GPUTime")
        threads = [row.get(k) for k in THREADS]
        cpu = None
        if not all(map(positive, [gpu, *threads])):
            reasons.add("missing_thread_or_gpu")
        else:
            # A close or longer thread interval prevents a GPU-only diagnosis.
            # This is a coincidence screen, not proof of which stage blocked.
            if gpu > advisor.budget and max(threads) >= .9 * gpu:
                reasons.add("thread_gpu_overlap")
            if verified:
                cpu = max(threads)
        if reasons - {"thread_gpu_overlap"}:
            settle = now + .75
        elif now < settle:
            reasons.add("settling")
        counts.update(sorted(reasons))
        trusted = not holds and not reasons
        clean += int(trusted)
        choice = advisor.observe(now, contexts=contexts, controls=controls or {},
                                 pass_ms={name: row.get(k) for name, k in COST.items()},
                                 rendered_ms=ms, gpu_ms=gpu, cpu_ms=cpu,
                                 opted_in=opted_in, benchmark=fixed, trusted=trusted)
        if choice:
            suggestions.append(dict(raw_index=i, **asdict(choice)))
    return dict(source_sha=evidence["source_sha"], capture_id=evidence["capture_id"],
                route=evidence["route"], target_hz=trace["target_hz"], active_rows=stop-first,
                fixed_benchmark=fixed, holds=holds, coincident_rows=dict(counts),
                local_samples=dict(memory), peak_local_fraction=peak, eligible_rows=clean,
                recommendations=suggestions)


def replay(root, label, **options):
    evidence = PlayEvidence.timings(root, label)
    source, = (root / "Tests" / label / "Saved/Profiling/CSV").glob("*.csv")
    with source.open("rb") as stream:
        data = stream.read((32 << 20) + 1)
    return analyze(evidence, _rows(data, evidence), **options)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("label")
    args = parser.parse_args()
    print(json.dumps(replay(args.root, args.label), allow_nan=False))
