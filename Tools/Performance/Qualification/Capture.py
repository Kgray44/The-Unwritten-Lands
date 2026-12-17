"""Read bounded UE 5.9 captures. Return only known counters and event classes."""
import csv
import heapq
import math
import re
from collections import Counter
from pathlib import Path

from Tools import FaceAudit, FrameAudit, VisitTiming
from . import FirTrial
from Tools.Performance.Observatory import ViewEvidence

SCHEMA = 1
TIMING = FrameAudit.TIMES + tuple("GPU/" + k for k in FaceAudit.SCOPES) + (
    "GPU/NaniteVisBuffer", "GPU/NaniteBasePass", "GPU/SlateUI", "GPU/Translucency",
    "Exclusive/GameThread/Animation", "Exclusive/GameThread/CharacterMovement",
    "Exclusive/GameThread/UI", "Exclusive/GameThread/Camera", "Exclusive/GameThread/Physics",
    "Exclusive/GameThread/UInstancedStaticMeshComponent_AddInstancesInternal",
    "Exclusive/GameThread/AsyncLoading", "Exclusive/GameThread/CsvProfiler",
    "Exclusive/GameThread/EventWait", "Exclusive/GameThread/EventWait/EndPhysics",
    "Exclusive/GameThread/EventWait/PostPhysics", "Exclusive/GameThread/Effects",
    "Exclusive/GameThread/NetworkIncoming", "Exclusive/RenderThread/EventWait",
    "Exclusive/GameThread/TickActors", "Exclusive/GameThread/Tickables",
    "Exclusive/GameThread/UpdateStreamingState", "CsvProfiler/UpdateLatencyMs",
    "Exclusive/RenderThread/AddPrimitiveSceneInfos", "Slate/GameThread/DrawWindows_Private",
)
GAUGES = FrameAudit.GAUGES + (
    "VirtualUsedMB", "MemoryFreeMB", "GPUMem/SystemBudgetMB", "GPUMem/SystemUsedMB",
    "RenderTargetPool/PeakUsedMB", "NaniteStreaming/RootAllocationMB", "NaniteStreaming/RootDataSizeMB",
    "TextureStreaming/StreamingPool", "GPUSceneInstanceCount", "PSO/PSOMisses", "PSO/PSOComputeMisses",
    "Replication/OutKBytes", "Replication/Ping", "SceneCulling/NumAddedInstances",
    "SceneCulling/NumRemovedInstances",
    "CPUUsage_Process", "CPUUsage_Idle",
)
SHOT = re.compile(r'(?i)(?:^|[\s";,=])(?:-\w*shots?\b|(?:highres)?screenshot\b|(?:highres)?shot\b|'
                  r'takescreenshot\b|bugscreenshot\b)')
EVENTS = {"input": "input.", "shader": "shader", "pso": "pso", "gc": "garbagecollect",
          "stream": "stream", "travel": "travel", "menu": "wayfinder", "island": "genesis_island"}


STAGING = re.compile(r'(?:^|[\s",=])-(?:ground|arrival|pipelineaudit)|-rillindex|'
                     r'GENESIS_(?:GROUND_|ARRIVAL|PIPELINE\b|RILL_INDEX)', re.I)
CAMERA = re.compile(r'-creeklenspair|GENESIS_LENS\b', re.I)
PULSE = re.compile(r'-cloudshadowpulse|GENESIS_SHADOW_PULSE|r\.VolumetricCloud\.ShadowMap\b', re.I)
MEADOW = re.compile(r'-meadowpulse|GENESIS_MEADOW_PULSE', re.I)
STEADY = re.compile(r'-(?:Steady|Reverse)Meadow|GENESIS_MEADOW_STEADY', re.I)
TIDAL = re.compile(r'-(?:CoarseOutlet|OutletCost|SurfaceDemand)|GENESIS_TIDAL_(?:VIEW|COST)', re.I)
OTHER_COAST = re.compile(r'-(?:ShoreRows|CompareJet|OutletFaces|OutletBlendReview|OutletLaceReview|OutletSprayReview|'
                          r'OutletSprayAudit|HideOutletSpray|HardFoamJoin|HardRainJoin|RingSweep|StepBurst|HideStepSpray|'
                          r'StepReview|WaterBeadAudit|HideWaterBeads)|'
                         r'GENESIS_BEAD\b|'
                         r'GENESIS_(?:SHORE_ROWS|JET_PAIR|TIDAL_FACES|TIDAL_BLEND|TIDAL_LACE|SPRAY_VIEW|FOAM_STRENGTH)', re.I)


def exclude_staging(text, *, creek_lens=False, shadow_pulse=False, meadow_pulse=False, steady=None,
                    outlet_cost=False, classic=False, settled=False):
    if ("-settlepair" in text.lower()) != settled or (not settled and "GENESIS_PAIR settled" in text):
        raise ValueError("Separate the settled start control")
    if ("-classicwalker" in text.lower()) != classic:
        raise ValueError("Separate the ClassicWalker comparison")
    if steady is not None and (not meadow_pulse or steady not in ("direct", "reverse")):
        raise ValueError("Invalid steady meadow selection")
    # 049 can change the build order without emitting a receipt. Ordinary
    # BED_LAYOUT markers are expected on the editor route and stay valid.
    if (STAGING.search(text) or (not creek_lens and CAMERA.search(text))
            or OTHER_COAST.search(text) or (not outlet_cost and TIDAL.search(text))
            or (steady is None and STEADY.search(text))
            or (not meadow_pulse and MEADOW.search(text))
            or (not shadow_pulse and PULSE.search(text))):
        raise ValueError("Separate staging, meadow, index and camera diagnostics from route timing")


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


def read_csv(path, long_run=False, expected_id=None, *, check_command=None, creek_lens=False, shadow_pulse=False,
             fir_arm=None, rain_profile=False, view_audit=False, meadow_pulse=False, steady=None,
             outlet_cost=False, stat_counts=False, surface=False, classic=False, settled=False):
    if (classic or settled) and (not creek_lens or not check_command or long_run):
        raise ValueError("Use the verified paired walker route")
    if surface and (not outlet_cost or not check_command or stat_counts or long_run):
        raise ValueError("Use the dedicated surface demand route")
    if stat_counts and not outlet_cost:
        raise ValueError("Use the dedicated fixed camera count diagnostic")
    if steady is not None and not meadow_pulse:
        raise ValueError("Steady visibility requires the paired meadow route")
    if meadow_pulse and (not creek_lens or shadow_pulse or fir_arm is not None or long_run):
        raise ValueError("Meadow pulse requires an isolated paired outlet diagnostic")
    diagnostic = creek_lens or shadow_pulse or fir_arm is not None or rain_profile or view_audit
    if outlet_cost and (diagnostic or long_run or not expected_id or not check_command):
        raise ValueError("Outlet profile requires one isolated log and command")
    if diagnostic and not (expected_id and check_command):
        raise ValueError("Diagnostic requires a bound log and route check")
    if view_audit and (long_run or creek_lens or shadow_pulse or rain_profile or fir_arm is not None):
        raise ValueError("Use the separate paired viewport route")
    if rain_profile and (long_run or creek_lens or shadow_pulse or fir_arm is not None):
        raise ValueError("Use the separate fixed-camera rain capture")
    # Bound the raw input and retained cells before using FrameAudit's late-header reader.
    # For long runs project to pacing only before buffering any rows.
    if path.stat().st_size > (2 << 30 if long_run else 32 << 20):
        raise ValueError("Use a bounded short capture or the pacing-only soak reader")
    trailer = []

    def lines(stream):
        cells = 0
        header = False
        frame_index = None
        for index, line in enumerate(iter(lambda: stream.readline(1 << 20), "")):
            if len(line) >= 1 << 20:
                raise ValueError("Oversized profiler row")
            cells += line.count(",") + 1
            if long_run and index > 400002:
                raise ValueError("Over 400000 intervals")
            if not long_run and (cells > 4_000_000 or index > 20002):
                raise ValueError("Capture exceeds window limits")
            if long_run and not header:
                row = next(csv.reader([line], strict=True))
                if row[:1] == ["EVENTS"]:
                    if row.count("FrameTime") != 1 or row.count("EVENTS") != 1:
                        raise ValueError("Ambiguous soak header")
                    if ViewEvidence.ORDINAL in row:
                        raise ValueError("Viewport audit cannot supply soak timings")
                    if any(k.lower().startswith("genesissurface") for k in row):
                        raise ValueError("Water demand audit cannot supply soak timings")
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
                    try:
                        dt = float(row[frame_index])
                    except ValueError:
                        raise ValueError("Invalid soak FrameTime") from None
                    yield "," + str(dt) + "\n"
                continue
            if line.startswith("[HasHeaderRowAtEnd]"):
                trailer.extend(next(csv.reader([line])))
            yield line

    with path.open(encoding="utf-8-sig", newline="") as stream:
        source = lines(stream)
        header, rows, context = FrameAudit.capture(source)
        if any(line.strip() for line in source):
            raise ValueError("Data after profile trailer")
    # UE can repeat unrelated DrawCall groups in paired PIE. Only reject
    # ambiguous fields that this reader consumes. Never select a duplicate.
    counts = Counter(header)
    if any(k.lower().startswith("genesissurface") for k in counts) != surface:
        raise ValueError("Mismatched surface demand columns")
    if any(k.startswith("COUNTS/") for k in counts) != stat_counts:
        raise ValueError("Mismatched per-stat count columns")
    if counts[ViewEvidence.ORDINAL] != int(view_audit):
        raise ValueError("Mismatched camera observer column")
    if any(counts[k] > 1 for k in ("EVENTS", *TIMING, *GAUGES)) or any(len(r) > len(header) for r in rows):
        raise ValueError("Ambiguous counters or oversized row")
    flags = set(context["flags"])
    identifiers = []
    if check_command and sum(k.lower() == "[commandline]" for k in trailer) != 1:
        raise ValueError("Missing or ambiguous route command")
    for i, key in enumerate(trailer):
        if key.lower() == "[csvid]" and i + 1 < len(trailer):
            identifiers.append(trailer[i + 1].upper())
        if key.lower() == "[commandline]":
            command = ",".join(trailer[i + 1:])
            if ("-csvstatcounts" in command.lower()) != stat_counts:
                raise ValueError("Mismatched count capture")
            FirTrial.control(command, fir_arm)
            ViewEvidence.control(command, view_audit)
            exclude_staging(command, creek_lens=creek_lens, shadow_pulse=shadow_pulse,
                            meadow_pulse=meadow_pulse, steady=steady, outlet_cost=outlet_cost, classic=classic,
                            settled=settled)
            check_steady(command, steady)
            pulse = [s.strip('"') for s in command.split() if MEADOW.search(s)]
            if pulse != (["-MeadowPulse"] if meadow_pulse else []):
                raise ValueError("Mismatched grass visibility diagnostic")
            if not check_command and re.search(r"-reach(?:immediate|audit|verify|terms)", command, re.I):
                raise ValueError("Use the reach diagnostic reader")
            if not check_command and "-glintcontrol" in command.lower():
                raise ValueError("Use the material control reader")
            # CreekReview requires this one legacy switch to enter its
            # fixed-camera profile branch. No screenshot command is valid.
            checked = command
            if rain_profile:
                if command.count("-CreekRainProfile") != 1 or command.count("-CoastShots") != 1:
                    raise ValueError("Missing creek profile route")
                checked = re.sub(r'(?<!\S)-CoastShots(?=[\s"]|$)', "", command)
            if SHOT.search(checked):
                raise ValueError("Separate screenshots from timings")
            if check_command:
                check_command(command)
            # Include value-bearing switches as in FaceAudit. Do not export
            # unknown tokens or the raw command.
            switches = {s.strip('"').lower().split("=", 1)[0] for s in command.split()}
            flags.update(k for k in FrameAudit.FLAGS if "-" + k.lower() in switches)
            break
        if key.lower() == "[csvmaxfilebytesreached]" and trailer[i + 1:i + 2] != ["0"]:
            raise ValueError("Capture hit byte limit")
    if expected_id is not None and identifiers != [expected_id.upper()]:
        raise ValueError("Capture and route log do not match")
    if not shadow_pulse and any(PULSE.search(row[0]) for row in rows):
        raise ValueError("Unexpected shadow pulse in the timed route")
    if any(SHOT.search(row[0]) or FirTrial.SELECTOR.search(row[0]) or MEADOW.search(row[0])
           or STEADY.search(row[0]) or TIDAL.search(row[0]) or OTHER_COAST.search(row[0]) for row in rows):
        raise ValueError("Screenshot or unexpected fir selector in timed events")
    return header, rows, sorted(flags)


def check_steady(command, steady):
    tokens = [s.strip('"') for s in command.split() if STEADY.search(s)]
    expected = ["-SteadyMeadow"] if steady else []
    if steady == "reverse":
        expected.append("-ReverseMeadow")
    if sorted(tokens) != sorted(expected):
        raise ValueError("Mismatched steady wind order")


HITCH_SIGNALS = ("GameThreadTime", "GPUTime", "CPUUsage_Idle", "CPUUsage_Process",
                 "Exclusive/GameThread/EventWait", "Exclusive/GameThread/Effects",
                 "Exclusive/GameThread/EventWait/EndPhysics", "Exclusive/GameThread/UI",
                 "Exclusive/GameThread/NetworkIncoming", "Exclusive/RenderThread/EventWait",
                 "PSO/PSOMisses", "PSO/PSOComputeMisses")


def hitch_groups(frames, trim, signals):
    """Join slow intervals separated by at most 250 ms of ordinary frames.

    Keep all counts and up to eight groups ranked by excess. Scope values
    on the same rows may refer to different CPU/GPU work. No times are added
    across scopes and no phase is dropped from the full pacing result.
    """
    threshold, gap, limit = 33.3, 250., 8
    groups = []
    elapsed = quiet = 0.
    slow = []
    ordinary = []
    for i, dt in enumerate(frames):
        if dt > threshold:
            if not groups or quiet > gap:
                groups.append(dict(start_ms=elapsed, indices=[], excess_ms=0.))
            group = groups[-1]
            group["indices"].append(i)
            group["end_ms"] = elapsed + dt
            group["excess_ms"] += dt - threshold
            slow.append(i)
            quiet = 0.
        else:
            quiet += dt
            ordinary.append(i)
        elapsed += dt

    def context(indices):
        result = {}
        for name, series in signals.items():
            # Gauge zeros are meaningful logger values. Zero-duration
            # scopes do not independently establish an active measurement.
            values = [series[i] for i in indices if series[i] is not None
                      and (series[i] > 0 or name in GAUGES)]
            result[name] = FrameAudit.summary(values)
        return result

    detail = []
    for g in sorted(groups, key=lambda item: -item["excess_ms"])[:limit]:
        indices = g.pop("indices")
        peak = max(indices, key=frames.__getitem__)
        detail.append(dict(g, first_raw=trim+indices[0], last_raw=trim+indices[-1],
                           peak_raw=trim+peak, peak_ms=frames[peak], hits=len(indices),
                           over_50=sum(frames[i] > 50. for i in indices),
                           coincident_slow_rows=context(indices)))
    return dict(threshold_ms=threshold, allowed_gap_ms=gap, group_count=len(groups),
                omitted_groups=max(0, len(groups)-limit), slow_count=len(slow),
                excess_ms=math.fsum(frames[i]-threshold for i in slow),
                slow_rows=context(slow), other_rows=context(ordinary), groups=detail)


def audit(path, trim=5, target=60, boundaries=(), long_run=False, expected_id=None, *, check_command=None):
    if not math.isfinite(target) or target <= 0 or trim < 0:
        raise ValueError("Invalid target or trim")
    header, raw, flags = read_csv(Path(path), long_run, expected_id, check_command=check_command)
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

    def markers(i):
        return [k for k, v in EVENTS.items() if v in rows[i][0].lower()]

    # Clock origins and producer latency differ. Preserve neighbours around
    # the peak and show simultaneous readings without assigning blame.
    detail = set(range(max(0, worst - 2), min(len(rows), worst + 3)))
    detail.update(heapq.nlargest(8, (i for i, t in enumerate(frames) if t > 33.3),
                                 key=frames.__getitem__))
    drilldown = {i: dict(raw_index=trim + i, event_classes=markers(i), values={}) for i in sorted(detail)}
    coincident = {}
    coverage = {}
    signals = {}
    for key in (("FrameTime",) if long_run else TIMING + GAUGES):
        # UE can write zero for absent scopes. Preserve gauge zeros, and
        # separately count zeros even when reporting only active scope costs.
        samples = [value(r, key) for r in rows]
        if key in HITCH_SIGNALS:
            signals[key] = samples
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
        if not excluded:
            for i, item in drilldown.items():
                if samples[i] is not None:
                    item["values"][key] = samples[i]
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
    for i, dt in enumerate(frames):
        if i in drilldown:
            drilldown[i]["start_ms_in_window"] = start_ms
        while part < len(parts) - 1 and start_ms >= 1000 * edges[part + 1]:
            part += 1
        parts[part].append(dt)
        start_ms += dt
    return dict(schema=SCHEMA, method="UE CsvProfile", pacing_only=long_run,
                ignored_duplicate_columns=None if long_run else len(header) - len(set(header)),
                raw_frames=len(raw), trim=trim, target_hz=target,
                flags=flags, pacing=stats, presented_hz=None, generated_hz=None,
                segments=[dict(start_s=start, pacing=pace(data, target)) for start, data in zip(edges, parts)],
                worst=dict(raw_index=trim + worst, event_classes=markers(worst), coincident=coincident),
                drilldown=list(drilldown.values()), counters=coverage,
                hitch_groups=None if long_run else hitch_groups(frames, trim, signals),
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
