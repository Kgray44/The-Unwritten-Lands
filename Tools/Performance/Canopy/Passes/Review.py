"""Match one completed timing log and CSV. Output only whitelisted counters and labels."""
import argparse
from bisect import bisect_left
import csv
from datetime import datetime
import json
import math
from pathlib import Path
import re

from Tools import FrameAudit, FaceAudit
from Tools.Performance.Qualification import Capture, Pair


TIMES = ("FrameTime", "GPUTime", "GPU/NaniteVisBuffer", "GPU/NaniteBasePass",
         "GPU/NaniteStreaming", "GPU/LumenSceneUpdate", "GPU/GPUSceneUpdate",
         "Exclusive/GameThread/UInstancedStaticMeshComponent_AddInstancesInternal",
         "Exclusive/RenderThread/AddPrimitiveSceneInfos", "Exclusive/RenderThread/RenderShadows",
         *("GPU/"+name for name in FaceAudit.SCOPES))
GAUGES = ("LightCount/All", "LightCount/UpdatedShadowMaps", "ShadowCacheUsageMB",
          "DrawCall/ShadowDepths", "DrawCall/Lights", "RHI/DrawCalls", "GPUSceneInstanceCount",
          "NaniteStreaming/RootAllocationMB", "NaniteStreaming/RootDataSizeMB",
          "SceneCulling/NumAddedInstances", "SceneCulling/NumRemovedInstances",
          "GPUMem/LocalUsedMB", "GPUMem/LocalBudgetMB")
FACES = ("Morning", "Golden", "Squall", "Tempest", "Moonlit")
VIEWS = {8: "Crosswind", 0: "OpenWater", 3: "Clearing", 4: "Forest", 5: "Edge"}
STAMP = r"^\[([\d.:-]+)\]\[\s*\d+\]"


def number(row, index):
    if index >= len(row) or not row[index]:
        return None
    value = float(row[index])
    if not math.isfinite(value) or value < 0:
        raise ValueError("Invalid selected counter")
    return value


def summarize(header, rows):
    if not rows:
        raise ValueError("Empty analysis window")
    scores = {}
    for key in (*TIMES, *GAUGES):
        if header.count(key) > 1:
            raise ValueError("Ambiguous field")
        if key not in header:
            scores[key] = None
            continue
        i = header.index(key)
        cells = [number(r, i) for r in rows]
        values = [v for v in cells if v is not None and (v > 0 or key in GAUGES)]
        scores[key] = dict(positive=sum(bool(v) for v in cells), zeros=cells.count(0.),
                           blank=cells.count(None), stats=FrameAudit.summary(values))
    pressure = []
    if all(k in header for k in GAUGES[-2:]):
        u, b = map(header.index, GAUGES[-2:])
        for row in rows:
            used, budget = number(row, u), number(row, b)
            if used is not None and budget:
                pressure.append(100*used/budget)
    return dict(n=len(rows), counters=scores, local_budget_pct=FrameAudit.summary(pressure))


def windows(text, flags, start):
    """Approximate using logger wall stamps and cumulative untrimmed CSV time."""
    if "PairedMoon" in flags:
        if "GENESIS_FACE selected=4 " not in text or "GENESIS_PAIRED_MOON direction=" not in text:
            raise ValueError("Missing moon selection")
        return {"early": (.5, 4.), "late": (8., 11.5)}
    if "FaceRoute" not in flags:
        return {}

    def seconds(stamp):
        return (datetime.strptime(stamp, "%Y.%m.%d-%H.%M.%S:%f") - start).total_seconds()

    stamps = [(seconds(t), int(i)) for t, i in re.findall(
        STAMP+r".*?GENESIS_FACE index=(\d+) cm=0\.000 ", text, re.M)]
    settled = [(seconds(t), int(i)) for t, i in re.findall(
        STAMP+r".*?GENESIS_FACE settled=(\d+) ", text, re.M)]
    if any(a[0] >= b[0] for a, b in zip(stamps, stamps[1:])):
        raise ValueError("Unordered camera confirmations")
    result = {}
    if "FaceSequence" in flags:
        if [i for _, i in settled] != list(range(5)) or [i for _, i in stamps] != list(range(8))*5:
            raise ValueError("Incomplete sequence")
        for j, (timestamp, index) in enumerate(stamps):
            face = j//8
            if timestamp <= settled[face][0] or (face < 4 and timestamp >= settled[face+1][0]):
                raise ValueError("Camera out of order")
            if index in VIEWS:
                result[FACES[face]+"/"+VIEWS[index]] = (timestamp-.8, timestamp-.2)
    elif "WindMotion" in flags:
        keys = ([8] if "WindDial" in flags else []) + [0, 3, 4, 5]
        if ([i for _, i in stamps] != [k for k in keys for _ in range(10)]
                or len(settled) != 1 or settled[0][1] != 3 or settled[0][0] >= stamps[0][0]):
            raise ValueError("Incomplete Tempest route")
        for j, key in enumerate(keys):
            result["Tempest/"+VIEWS[key]] = (stamps[10*j+1][0], stamps[10*j+8][0])
    else:
        raise ValueError("Unsupported FaceRoute schedule")
    return result


def review(log, profile):
    if log.stat().st_size > 8 << 20:
        raise ValueError("Use one bounded route log")
    text = log.read_text(encoding="utf-8-sig", errors="replace")
    if re.search(r"GENESIS_REVIEW YIELD|Fatal error:|Ensure condition failed|LogPython: Error:|"
                 r"video memory has been exhausted|marking job queue overflow|LogScreenshot:|"
                 r"Default Material will be used|Failed to compile Material", text, re.I):
        raise ValueError("Diagnostic or screenshot in run")
    command, = re.findall(r"LogInit: Command Line: (.*)", text)
    if Capture.SHOT.search(command):
        raise ValueError("Capture separately")
    (stamp, uid), = re.findall(STAMP+r".*?Capture started\. CSV ID: ([A-Fa-f0-9]{32})\b", text, re.M)
    start = datetime.strptime(stamp, "%Y.%m.%d-%H.%M.%S:%f")
    header, rows, flags = Capture.read_csv(profile, expected_id=uid)
    if "PairAudit" in flags:
        route = "PAIR"
        if "PairedMoon" not in flags:
            Pair.evidence(log)
    elif "FaceAudit" in flags:
        route = "FACE"
    elif "-wakeprofile" in command.lower().split():
        route = "WAKE"
    elif "ShoreWalk" in flags:
        route = "PIE"
    else:
        raise ValueError("Unknown route")
    passed = "GENESIS_"+route+" PASS"
    ended, closed = "Capture Ended. Writing CSV", "Log file closed,"
    if any(text.count(k) != 1 or not text.index("Capture started.") < text.index(k) < text.index(closed)
           for k in (passed, ended)) or text.count(closed) != 1:
        raise ValueError("Incomplete run")
    elapsed = [0.]
    i = header.index("FrameTime")
    for row in rows:
        dt = number(row, i)
        if not dt:
            raise ValueError("Missing interval")
        elapsed.append(elapsed[-1]+dt/1000)
    segments = {}
    for name, (a, b) in windows(text, flags, start).items():
        if not elapsed[5] <= a < b <= elapsed[-6]:
            raise ValueError("Window outside trimmed capture")
        part = rows[bisect_left(elapsed, a):bisect_left(elapsed, b)]
        segments[name] = dict(start_s=a, end_s=b, **summarize(header, part))
    light_groups = {}
    if "PairedMoon" in flags and "LightCount/All" in header:
        column = header.index("LightCount/All")
        for count in (1, 2):
            group = [row for row in rows[5:-5] if number(row, column) == count]
            if group:
                light_groups[str(count)] = summarize(header, group)
    return dict(route=route, flags=flags, raw=len(rows), trim=5, by_reported_lights=light_groups,
                retained=summarize(header, rows[5:-5]), approximate_windows=segments)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("profile", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(review(args.log, args.profile), allow_nan=False, indent=2))
    except (OSError, ValueError, IndexError, csv.Error):
        parser.error("Invalid, incompatible or incomplete private capture")
