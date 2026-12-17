"""Read bounded UE 5.9 captures. Return only known counters and event classes."""
import csv
import math
import re
from pathlib import Path

from Tools import FaceAudit, FrameAudit, VisitTiming

SCHEMA = 1
TIMING = FrameAudit.TIMES + tuple("GPU/" + k for k in FaceAudit.SCOPES) + (
    "GPU/NaniteVisBuffer", "GPU/NaniteBasePass", "GPU/SlateUI", "GPU/Translucency",
    "Exclusive/GameThread/Animation", "Exclusive/GameThread/CharacterMovement",
    "Exclusive/GameThread/UI", "Exclusive/GameThread/Camera", "Exclusive/GameThread/Physics",
    "Exclusive/GameThread/UInstancedStaticMeshComponent_AddInstancesInternal",
    "Exclusive/GameThread/AsyncLoading", "Exclusive/GameThread/CsvProfiler",
    "Exclusive/RenderThread/AddPrimitiveSceneInfos", "Slate/GameThread/DrawWindows_Private",
)
GAUGES = FrameAudit.GAUGES + (
    "VirtualUsedMB", "MemoryFreeMB", "GPUMem/SystemBudgetMB", "GPUMem/SystemUsedMB",
    "RenderTargetPool/PeakUsedMB", "NaniteStreaming/RootAllocationMB", "NaniteStreaming/RootDataSizeMB",
    "TextureStreaming/StreamingPool", "GPUSceneInstanceCount", "PSO/PSOMisses", "PSO/PSOComputeMisses",
    "Replication/OutKBytes", "Replication/Ping", "SceneCulling/NumAddedInstances",
    "SceneCulling/NumRemovedInstances",
)
SHOT = re.compile(r'(?i)(?:^|[\s";,=])(?:-\w*shots?\b|(?:highres)?screenshot\b|(?:highres)?shot\b|'
                  r'takescreenshot\b|bugscreenshot\b)')
EVENTS = {"input": "input.", "shader": "shader", "pso": "pso", "gc": "garbagecollect",
          "stream": "stream", "travel": "travel", "menu": "wayfinder", "island": "genesis_island"}


def pace(values, target):
    n = len(values)
    if not n:
        return None
    elapsed = math.fsum(values)
    tail = (n + 99) // 100
    return {**FrameAudit.summary(values), "mean_ms": elapsed / n,
            "elapsed_s": elapsed / 1000, "engine_hz": 1000 * n / elapsed,
            "low_1pct_hz": 1000 * tail / math.fsum(sorted(values)[-tail:]),
            "over_budget": sum(v > 1000 / target for v in values),
            "over_33_3_ms": sum(v > 33.3 for v in values),
            "over_50_ms": sum(v > 50 for v in values),
            "hitches_over_50_per_min": 60000 * sum(v > 50 for v in values) / elapsed}


def read_csv(path, long_run=False):
    # Bound the raw input and retained cells before using FrameAudit's late-header reader.
    # Longer runs must be split into ordered, separately labelled windows.
    if path.stat().st_size > (2 << 30 if long_run else 32 << 20):
        raise ValueError("Use a bounded short capture or the pacing-only soak reader")
    trailer = []

    def lines(stream):
        cells = 0
        header = False
        frame_index = None
        for index, line in enumerate(stream):
            cells += line.count(",") + 1
            if long_run and index > 400002:
                raise ValueError("Over 400000 intervals")
            if not long_run and (cells > 4_000_000 or index > 20002):
                raise ValueError("Capture exceeds window limits")
            if long_run and not header:
                row = next(csv.reader([line], strict=True))
                if row[:1] == ["EVENTS"]:
                    if row.count("FrameTime") != 1 or len(set(row)) != len(row):
                        raise ValueError("Ambiguous soak header")
                    if not index:
                        initial = row
                        frame_index = row.index("FrameTime")
                    elif row[:len(initial)] != initial:
                        raise ValueError("Inconsistent soak header")
                    else:
                        header = True
                    yield "EVENTS,FrameTime\n"
                else:
                    if not row or frame_index is None or len(row) <= frame_index or SHOT.search(row[0]):
                        raise ValueError("Missing frame or screenshot in soak")
                    # Avoid retaining hundreds of columns for a half-hour route.
                    yield "," + str(float(row[frame_index])) + "\n"
                continue
            if line.startswith("[HasHeaderRowAtEnd]"):
                trailer.extend(next(csv.reader([line])))
            yield line

    with path.open(encoding="utf-8-sig", newline="") as stream:
        source = lines(stream)
        header, rows, context = FrameAudit.capture(source)
        if any(line.strip() for line in source):
            raise ValueError("Data after profile trailer")
    if len(header) != len(set(header)) or any(len(r) > len(header) for r in rows):
        raise ValueError("Ambiguous counters or oversized row")
    for i, key in enumerate(trailer):
        if key.lower() == "[commandline]":
            if SHOT.search(",".join(trailer[i + 1:])):
                raise ValueError("Separate screenshots from timings")
            break
        if key.lower() == "[csvmaxfilebytesreached]" and trailer[i + 1:i + 2] != ["0"]:
            raise ValueError("Capture hit byte limit")
    if any(SHOT.search(row[0]) for row in rows):
        raise ValueError("Screenshot event in timed run")
    return header, rows, context["flags"]


def audit(path, trim=5, target=60, boundaries=(), long_run=False):
    if not math.isfinite(target) or target <= 0 or trim < 0:
        raise ValueError("Invalid target or trim")
    header, raw, flags = read_csv(Path(path), long_run)
    rows = raw[trim:len(raw) - trim]
    if not rows:
        raise ValueError("No retained frames")
    columns = {k: i for i, k in enumerate(header)}

    def value(row, key):
        index = columns.get(key)
        if index is None or index >= len(row) or not row[index]:
            return None
        try:
            v = float(row[index])
        except ValueError:
            raise ValueError(f"Invalid {key}") from None
        if not math.isfinite(v) or v < 0:
            raise ValueError(f"Invalid {key}")
        return v

    frames = [value(r, "FrameTime") for r in rows]
    if not all(frames):
        raise ValueError("Missing or zero frame time")
    worst = frames.index(max(frames))
    events = rows[worst][0].lower()
    coincident = {}
    coverage = {}
    for key in (("FrameTime",) if long_run else TIMING + GAUGES):
        # UE can write zero for absent scopes. Preserve gauge zeros, and
        # separately count zeros even when reporting only active scope costs.
        samples = [value(r, key) for r in rows]
        excluded = key == "RenderThreadTime" and "PairAudit" in flags
        positive_only = key in TIMING or key.endswith("BudgetMB")
        valid = [v for v in samples if v is not None and (v or not positive_only)]
        if excluded:
            valid = []
        coverage[key] = dict(present=key in columns, blank=samples.count(None),
                             zeros=samples.count(0.), excluded=excluded,
                             stats=FrameAudit.summary(valid))
        if valid and key.startswith("PSO/"):
            coverage[key]["total"] = math.fsum(valid)
        if valid and samples[worst] is not None and (samples[worst] or not positive_only):
            coincident[key] = samples[worst]
    pressure = []
    for row in rows:
        budget, usage = value(row, "GPUMem/LocalBudgetMB"), value(row, "GPUMem/LocalUsedMB")
        if budget and usage is not None:
            pressure.append(100 * usage / budget)
    stats = pace(frames, target)
    edges = [0., *boundaries, stats["elapsed_s"]]
    if any(not math.isfinite(b) or b <= a for a, b in zip(edges, edges[1:])):
        raise ValueError("Use increasing segment boundaries inside the retained window")
    parts = [[] for _ in edges[1:]]
    part = 0
    start_ms = 0.
    for dt in frames:
        while part < len(parts) - 1 and start_ms >= 1000 * edges[part + 1]:
            part += 1
        parts[part].append(dt)
        start_ms += dt
    return dict(schema=SCHEMA, method="UE CsvProfile", pacing_only=long_run,
                raw_frames=len(raw), trim=trim, target_hz=target,
                flags=flags, pacing=stats, presented_hz=None, generated_hz=None,
                segments=[dict(start_s=start, pacing=pace(data, target)) for start, data in zip(edges, parts)],
                worst=dict(raw_index=trim + worst, event_classes=[k for k, v in EVENTS.items() if v in events],
                           coincident=coincident), counters=coverage,
                local_usage_pct_of_budget=FrameAudit.summary(pressure))


def builds(log):
    """One entry per reported build, including previews. No path, time, digest or arbitrary mesh names."""
    if log.stat().st_size > 64 << 20:
        raise ValueError("Use one bounded log")
    with log.open(encoding="utf-8-sig", errors="replace") as file:
        records = VisitTiming.island_builds(file)
    return [dict(sample_ms=b["sample_ms"], ground_mesh_ms=b["ground_mesh_ms"], build_ms=b["build_ms"],
                 vertices=b["vertices"], generated=[
                     dict(kind={"SM_FirNanite": "fir", "SM_BoulderFit": "rock"}.get(i["mesh"], "other"),
                          count=i["count"], placement_ms=i["placement_ms"], register_ms=i["register_ms"])
                     for i in b["batches"]]) for b in records]
