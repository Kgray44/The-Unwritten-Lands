"""Untrimmed engine intervals for a closed gameplay CsvProfile.

Boot CSVs include UE initialization, on an end-to-end frame clock. Never
equate their aggregate with steady play or compare across clock modes.
Boundaries are zero-based raw row indices, not engine or presented frames.
Match run, route, settings and exposure independently before comparing.
"""
import csv
import heapq
import json
import math
import re
from collections import Counter
from pathlib import Path
from threading import Lock

from Tools import FrameAudit
from . import Capture, WorldWork


_CSV_LOCK = Lock()


# Only public, named counters. Arbitrary event text, column names, metadata
# and ExecCmds can contain private paths, arguments and world information.
TIMES = Capture.TIMING + (
    "Exclusive/GameThread/DeferredTickTime", "Exclusive/GameThread/TickTime",
    "Exclusive/GameThread/WorldTickTime", "RenderThreadIdle/Total", "RenderThreadIdle/CriticalPath",
    "RenderThreadIdle/NonCriticalPath", "RenderThreadIdle/SwapBuffer", "RenderThreadIdle/GPUQuery",
    "GPU/TemporalSuperResolution", "GPU/RenderDeferredLighting",
    "GPU/ShadowDepths", "GPU/ShadowProjection",
    "GameThreadTime_CriticalPath", "RenderThreadTime_CriticalPath",
    "Exclusive/GameThread/GarbageCollection", "Exclusive/GameThread/GarbageCollectionFull",
    "Exclusive/GameThread/FlushAsyncLoading", "Exclusive/GameThread/UpdateLevelStreaming",
    "Exclusive/GameThread/RenderAssetStreaming", "Exclusive/GameThread/EventWait/RenderAssetStreaming",
    "Exclusive/GameThread/Landscape", "Exclusive/GameThread/EndOfFrameUpdates",
    "Exclusive/RenderThread/RemovePrimitiveSceneInfos", "Exclusive/RenderThread/UpdatePrimitiveInstances",
    "Exclusive/RenderThread/InitRenderResource", "Exclusive/RenderThread/InitViews_Shadows",
    "Exclusive/RenderThread/RenderShadows", "Exclusive/RenderThread/Water",
    "FileIO/FAsyncLoadingThread/AsyncLoadingTime",
    "Exclusive/AllWorkers/FPrimitiveSceneInfo_CacheMeshDrawCommands",
    "Exclusive/AllWorkers/FPrimitiveSceneInfo_CacheNaniteMaterialBins",
    "FileIO/GameThread/AsyncLoadingTime", "TextureStreaming/RenderAssetStreamingUpdate",
    "GPU/DistanceFields", "GPU/GlobalDistanceFieldUpdate", "GPU/VisibilityCommands",
    "GPU/UpdateLumenSceneBuffers", "GPU/GPUSceneUpdate", "GPU/NaniteStreaming",
    "GPU/Prepass", "GPU/HZB", "GPU/BeginOcclusionTests", "GPU/LightGrid",
    "GPU/CaptureConvolveSkyEnvMap", "GPU/LumenSceneUpdate", "GPU/Postprocessing",
    "GPU/VirtualTextureUpdate", "GPU/Unaccounted", "GPU/MotionBlur",
    "GameThread/StreamFoamTotal", "GameThread/StreamFoamSubmit", "GameThread/StreamFoamTransport",
    "GenesisRainPrepareMs", "GenesisRainSubmitMs",
) + tuple("ULWorld/GameThread/"+s for s in WorldWork.TAGS) + tuple(
    "GameThread/"+s for s in ("GazePresentation", "GazeResolve", "GazeSweep", "WandererSoles",
                              "WandererSeat")) + tuple("GameThread/Wanderer"+s for s in ("Cloth", "Guides", "Hair", "Tunic", "Display",
                                           "Pose", "Shade", "Exposure", "HiddenHair"))
GAUGES = Capture.GAUGES + (
    "PSO/GraphicsPSOHitch", "PSO/ComputePSOHitch",
    "TransientResourceCreateCount", "TransientMemoryUsedMB", "TransientMemoryAliasedMB",
    "RenderTargetPool/UnusedMB", "ShadowCacheUsageMB", "FileIO/PerFrameKB",
    "IoDispatcher/PendingIoRequests", "IoDispatcherFileBackend/FrameFilesystemBytesReadKB",
    "FileIO/QueuedPackagesQueueDepth", "StreamableManager/StreamablesInFlight",
    "LevelStreaming/NumLevelsLoading", "LevelStreaming/NumLevelsPendingPurge",
    "TextureStreaming/PendingStreamInData", "TextureStreaming/DesiredDataLoadedPercent",
    "TextureStreaming/TemporaryPool", "TextureStreaming/ResidentMeshMem",
    "TextureStreaming/CachedMips", "TextureStreaming/WantedMips", "TextureStreaming/SafetyPool",
    "TextureStreaming/StreamedMeshMem", "TextureStreaming/NonStreamingMips",
    "FileIO/PakPrecacherBlockMemoryMB",
    "PSO/PSOMissesOnHitch", "PSO/PSOPrevFrameMissesOnHitch",
    "PSO/PSOComputeMissesOnHitch", "PSO/PSOComputePrevFrameMissesOnHitch",
    "Shaders/ShaderMemoryMB", "Shaders/NumShadersLoaded", "Shaders/NumShadersCreated",
    "StreamFoamProbes", "StreamFoamHits", "StreamFoamRepeat", "GenesisRainRebuilds",
) + tuple("PSOPrecacheCompiling/"+s for s in (
    "TotalCompletedPSOPrecompiles", "PSOPrecompileQueueLength",
    "PSOGraphicsPrecompilesInProgress", "PSOComputePrecompilesInProgress",
    "LowPriorityPrecacheInFlight", "MediumPriorityPrecacheInFlight",
    "HighPriorityPrecacheInFlight", "HighestPriorityPrecacheInFlight",
))


def _pace(values, target):
    result = Capture.pace(values, target)
    n = len(values)
    slow = (n + 999) // 1000
    ordered = sorted(values)
    # Nearest rank, as in FrameAudit. Low Hz uses the slowest ceil(N/1000)
    # intervals. These estimates collapse to a single row for short traces.
    result.update(p999=ordered[(999*n - 1)//1000], low_0_1pct_hz=1000*slow/math.fsum(ordered[-slow:]),
                  slowest_0_1pct_count=slow, slowest_1pct_count=(n+99)//100)
    return result


def _sample(row, index, key):
    if index >= len(row) or not row[index]:
        return None
    value = float(row[index])
    # UE 5.9 RHI/Private/PipelineStateCache.cpp:4111–4135 reports -1
    # specifically for an interval without a PSO hitch flag.
    if key.startswith("PSO/") and key.endswith("OnHitch") and value == -1:
        return value
    if value < 0 or not math.isfinite(value):
        raise ValueError(f"Invalid {key}")
    return value


def summarize(path, *, expected_id=None, target=165, boundaries=(), begin=None, end=None):
    """Return a full JSON-ready trace, optionally also [begin,end) in active.

    The caller must establish the control interval from independent evidence.
    There is no automatic exclusion based on cost, and no implied display FPS.
    """
    if isinstance(target, bool) or not math.isfinite(target) or target <= 0:
        raise ValueError("Positive target Hz required")
    boot = False

    def check(command):
        nonlocal boot
        boot = bool(re.search(r'(?i)(?:^|[\s"])-csvCaptureFrames=', command))
        # Frame-indexed commands use ':' as a delimiter, unlike ExecCmds.
        if Capture.SHOT.search(command.replace(":", " ")):
            raise ValueError("Separate screenshots from gameplay timing")

    # In packaged 093 the pre-init event cell alone can exceed 170 KiB.
    # Match the existing physical-row bound. The CSV parser limit is global.
    with _CSV_LOCK:
        previous = csv.field_size_limit(1 << 20)
        try:
            header, rows, flags = Capture.read_csv(Path(path), expected_id=expected_id, check_command=check)
        finally:
            csv.field_size_limit(previous)
    counts = Counter(header)
    keys = tuple(dict.fromkeys(TIMES + GAUGES))
    # UE 5.9 can append another ShadowCacheUsageMB when a new shadow
    # counter group appears. Neither column identifies the owning view.
    # Discard both copies of this optional gauge. No timing or budget
    # input has this exception.
    dropped = [k for k in ("ShadowCacheUsageMB",) if counts[k] > 1]
    if any(counts[k] > 1 and k not in dropped for k in keys):
        raise ValueError("Ambiguous gameplay counters")
    if "PairAudit" in flags:
        raise ValueError("Use the paired-world reader")
    columns = {k: i for i, k in enumerate(header) if k not in dropped}
    frames = [_sample(row, columns["FrameTime"], "FrameTime") for row in rows]
    if not frames or not all(frames):
        raise ValueError("Missing or zero FrameTime")
    n = len(rows)
    cuts = (0, *boundaries, n)
    if any(type(k) is not int for k in cuts) or any(a >= b for a, b in zip(cuts, cuts[1:])):
        raise ValueError("Use increasing interior frame indices")
    start = 0 if begin is None else begin
    stop = n if end is None else end
    if type(start) is not int or type(stop) is not int or not 0 <= start < stop <= n:
        raise ValueError("Invalid active interval")
    segments = [dict(begin_raw=a, end_exclusive=b, pacing=_pace(frames[a:b], target))
                for a, b in zip(cuts, cuts[1:])]
    result = dict(schema=1, method="UE CsvProfile", boot_capture=boot, raw_frames=n, trim=0,
                  excluded_ambiguous=dropped,
                  target_hz=target, frame_ms=frames, segments=segments, presented_hz=None, generated_hz=None,
                  **_window(columns, keys, rows, frames, 0, target))
    if begin is not None or end is not None:
        result["active"] = _window(columns, keys, rows[start:stop], frames[start:stop], start, target)
    json.dumps(result, allow_nan=False)
    return result


def _window(columns, keys, rows, frames, start, target):
    n = len(frames)
    peaks = heapq.nlargest(10, range(n), key=frames.__getitem__)
    worst = [dict(raw_index=start+i, frame_ms=frames[i], coincident={}) for i in peaks]
    coverage = {}
    for key in keys:
        scope = key in TIMES
        record = dict(present=key in columns, blank=n, zeros=0, stats=None)
        coverage[key] = record
        if key not in columns:
            continue
        values = [_sample(row, columns[key], key) for row in rows]
        # Scopes may be zero-filled when inactive. Keep their zero count
        # separately. Include observed zero gauges, except unknown budgets.
        positive_only = scope or key.endswith("BudgetMB")
        if key.endswith("OnHitch"):
            record["no_hitch"] = values.count(-1.)
        valid = [v for v in values if v is not None and v >= 0 and (v > 0 or not positive_only)]
        record.update(blank=values.count(None), zeros=values.count(0.), stats=FrameAudit.summary(valid))
        if valid:
            record["stats"].update(minimum=min(valid), mean=math.fsum(valid)/len(valid))
            # The active mean and the amortized cost of the recorded
            # scope across a complete window answer different questions.
            if scope:
                record["observed_ms"] = math.fsum(valid)
                record["ms_per_interval"] = None if record["blank"] else record["observed_ms"]/n
            if key.startswith("PSOPrecacheCompiling/"):
                record["last"] = values[-1]
            if key in ("PSO/PSOMisses", "PSO/PSOComputeMisses"):
                record["total"] = math.fsum(valid)
        # Row alignment shows coincidence only. Pipeline stages can refer
        # to different images. Never add overlapping CPU or GPU scopes.
        for i, entry in zip(peaks, worst):
            v = values[i]
            if v is not None and v >= 0 and (v > 0 or not positive_only):
                entry["coincident"][key] = v
    budget, used = "GPUMem/LocalBudgetMB", "GPUMem/LocalUsedMB"
    margins = []
    if budget in columns and used in columns:
        for row in rows:
            cap = _sample(row, columns[budget], budget)
            usage = _sample(row, columns[used], used)
            if cap and usage is not None:
                margins.append(cap - usage)
    return dict(begin_raw=start, end_exclusive=start+n, pacing=_pace(frames, target),
                counters=coverage, worst_frames=worst,
                local_margin_mib=dict(n=len(margins), minimum=min(margins, default=None)))
