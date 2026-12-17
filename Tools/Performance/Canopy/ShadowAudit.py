"""Replay one closed UE log, including startup and shutdown, without launching UE.

Inspection accepts historical logs. An explicit --route checks only the clock,
identity and warnings in one ShadowWalk log. It cannot certify render-path use,
route fidelity, frame pacing or long-term shadow stability.
"""
import argparse
from collections import Counter
from datetime import datetime
import json
import math
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
import VisitTiming


SHORT = (1, 7, 10, 15, 18, 21, 25, 31, 35, 37, 38)
SOAK = (1, 6, 15, 125, 250, 375, 460, 480)
WINDWARD = {"-ShadowStress", "-ShadowWindward", "-WaymarkTest"}
# ShadowWalk's ordinary island is distinct from the showcase and stress seeds.
ROUTES = {
    "showcase": ("d72754bc", 8285, SHORT, {"-FiveFaces"}),
    "stress": ("ca62fc4c", 8876, SHORT, {"-ShadowStress", "-WaymarkTest"}),
    "clearing": ("329c796b", 7992, SOAK, {"-ShadowStress", "-ShadowSoak", "-WaymarkTest"}),
    "windward031": ("65c76b9b", 7381, SHORT, WINDWARD),
    "windward032": ("65c76b9b", 7342, SHORT, WINDWARD),
    "windward031-soak": ("65c76b9b", 7381, SOAK, WINDWARD | {"-ShadowSoak"}),
    "windward032-soak": ("65c76b9b", 7342, SOAK, WINDWARD | {"-ShadowSoak"}),
}
FLAGS = {"-ShadowWalk", "-ShadowStress", "-FiveFaces", "-ShadowSoak", "-WaymarkTest",
         "-ShadowDiag", "-ShadowShots", "-NaniteTrial", "-ShadowStock", "-unattended",
         "-ShadowSample", "-ShadowWindward", "-DisableAllScreenMessages"}
OVERFLOW = {
    "marking_queue": "non-nanite marking job queue overflow",
    "page_pool": "page pool overflow",
    "visible_instances": "non-nanite visible instances buffer overflow",
    "lights": "one pass projection max lights overflow",
}
OVERLAP = re.compile(r"Non-Nanite VSM page overlap performance Warning, (\d+),")
CVAR = re.compile(r'r\.Shadow\.Virtual\.(ResolutionLodBiasDirectional(?:Moving)?|AllowScreenOverflowMessages)'
                  r' = "(-?\d+(?:\.\d+)?)"\s+LastSetBy:')
FALLBACK = re.compile(r"GENESIS_NANITE asset=SM_FirNanite source_triangles=(\d+) "
                      r"fallback=\(\((\d+), 1\), \((\d+), 1\), \((\d+), 1\)\)")


def clock(stamp):
    return datetime.strptime(stamp, "%Y.%m.%d-%H.%M.%S:%f")


def audit(lines, route=None):
    flags = set()
    failures = Counter()
    overlaps = Counter()
    peak = None
    first_overflow = None
    bias = None
    moving = None
    messages = None
    commands = 0
    closed = 0
    fallback = None

    def scan():
        nonlocal peak, first_overflow, bias, moving, messages, closed, commands, fallback
        for line in lines:
            if "LogInit: Command Line:" in line:
                tokens = {word.lower() for word in line.split()}
                flags.update(flag for flag in FLAGS if flag.lower() in tokens)
                commands += 1
            if "Log file closed," in line:
                closed += 1
            if m := CVAR.search(line):
                if m[1] == "AllowScreenOverflowMessages":
                    messages = float(m[2])
                    if messages != 1:
                        failures["messages_disabled"] += 1
                else:
                    if m[1].endswith("Moving"):
                        moving = float(m[2])
                    else:
                        bias = float(m[2])
                    if route and float(m[2]) != 0:
                        failures["nonstandard_bias"] += 1
            if "LogRenderer:" in line:
                if m := OVERLAP.search(line):
                    peak = max(peak or 0, int(m[1]))
                    # Never infer a fir from an anonymous component number.
                    kind = ("hism" if "HierarchicalInstancedStaticMeshComponent" in line
                            else "character" if "CharacterMesh" in line else "other")
                    overlaps[kind] += 1
                lower = line.lower()
                if "overflow" in lower and ("[vsm]" in lower or "virtual shadow map" in lower):
                    issue = next((k for k, label in OVERFLOW.items() if label in lower), "other_vsm")
                    failures[issue] += 1
                    if first_overflow is None:
                        stamp = re.match(r"^\[([\d.:-]+)\]", line)
                        first_overflow = (clock(stamp[1]) if stamp else None, bias is None)
            if "LogMaterial:" in line and ("missing usage flag Nanite" in line
                                           or "Default Material will be used" in line
                                           or "Failed to compile Material" in line):
                failures["material_failure"] += 1
            if any(marker in line for marker in ("Fatal error:", "Ensure condition failed:",
                                                  "Video memory has been exhausted", "LogPython: Error:")):
                failures["runtime_error"] += 1
            if m := FALLBACK.search(line):
                fallback = dict(source_triangles=int(m[1]), lod_triangles=list(map(int, m.groups()[1:])))
            yield line

    builds = []
    flex = None
    checkpoints = []
    samples = []
    terminal = []
    start = end = None
    for stamp, event, body in VisitTiming.events(scan()):
        if event == "GENESIS_FLEX" and body.startswith("layer=1 "):
            flex = body == "layer=1 material=MI_NaniteNeedles wpo=1"
        elif event == "GENESIS_ISLAND":
            if flex is None:  # editor preview has no game-world FLEX marker
                continue
            for batch in body["batches"]:
                if batch["mesh"] not in {"SM_Fir", "SM_FirRange", "SM_FirNanite"}:
                    continue
                if not re.fullmatch(r"[0-9a-fA-F]{8}", body["digest"]):
                    raise ValueError("invalid digest")
                builds.append(dict(digest=body["digest"].lower(), mesh=batch["mesh"],
                                   nanite_needles_wpo=flex, generated=batch["count"],
                                   placement_ms=batch["placement_ms"], register_ms=batch["register_ms"],
                                   island_ms=body["build_ms"], stamp=clock(stamp)))
            flex = None
        elif event == "GENESIS_CANOPY":
            row = list(map(float, body.split()))
            if len(row) != 11 or not all(math.isfinite(x) for x in row):
                raise ValueError("invalid view or weather")
            samples.append(row)
        elif event == "GENESIS_SHADOW":
            if m := re.match(r"t=(\d+(?:\.\d+)?) ", body):
                if terminal:
                    failures["event_after_terminal"] += 1
                checkpoints.append(float(m[1]))
                start = start or clock(stamp)
                end = clock(stamp)
            else:
                outcome = body.split()[0]
                if outcome == "FAIL":
                    failures["script_failure"] += 1
                terminal.append(outcome)
        elif event == "GENESIS_REVIEW" and body.startswith("YIELD"):
            terminal.append("DEFER")
        if max(len(builds), len(checkpoints), len(samples)) > 128 or len(terminal) > 8:
            raise ValueError("unexpected number of route events")

    elapsed = round((end-start).total_seconds(), 3) if start else None
    if route:
        digest, trees, timed, required = ROUTES[route]
        required = required | {"-ShadowWalk", "-unattended"}
        # Keep diagnostics and screenshots separate from route identity.
        if commands != 1 or flags - {"-ShadowShots", "-ShadowDiag", "-NaniteTrial", "-ShadowSample"} != required:
            failures["route_flags"] += 1
        if (len(builds) != 1 or builds[0]["digest"] != digest or builds[0]["generated"] != trees
                or builds[0]["mesh"] != "SM_FirNanite" or not builds[0]["nanite_needles_wpo"]):
            failures["unexpected_grove"] += 1
        if bias is None or messages is None:
            failures["missing_readback"] += 1
        if flags & {"-ShadowSample", "-ShadowWindward"}:
            if moving is None or tuple(s[0] for s in samples) != timed:
                failures["missing_context"] += 1
            elif any(b[1] <= a[1] for a, b in zip(samples, samples[1:])):
                failures["nonmonotonic_clock"] += 1
        if (closed != 1 or terminal != ["PASS"] or tuple(checkpoints) != timed
                or elapsed is None or elapsed < timed[-1] - timed[0] - 0.5):
            failures["incomplete_route"] += 1

    seconds = None
    if first_overflow and first_overflow[0]:
        # Use the latest completed game-world build preceding the warning.
        previous = [b for b in builds if b["stamp"] <= first_overflow[0]]
        if previous:
            seconds = round((first_overflow[0]-previous[-1]["stamp"]).total_seconds(), 3)
    for build in builds:
        del build["stamp"]
    return dict(route=route, flags=sorted(flags), closed=closed == 1, builds=builds,
                fallback=fallback, message_readback=messages, directional_bias=bias, moving_bias=moving,
                overlaps_by_component=dict(overlaps), max_reported_pages=peak,
                first_overflow_s_after_build=seconds,
                overflow_before_bias_readback=first_overflow[1] if first_overflow and bias is not None else None,
                checkpoint_span_s=elapsed, script_pass=terminal == ["PASS"],
                findings=dict(failures), deferred="DEFER" in terminal, context=samples)


def compare_views(a, b):
    """Expose route drift, with no automatic threshold for equivalent images."""
    if (not a["route"] or a["route"] != b["route"] or a["flags"] != b["flags"]
            or any(x["findings"] or not x["context"] for x in (a, b))):
        raise ValueError("need two complete, sampled runs with identical route and flags")
    def drift(left, right):
        # t, server seconds, xyz camera cm, pitch/yaw, xy wind m/s, gust, rain
        return (abs(left[1]-right[1]), math.dist(left[2:5], right[2:5]),
                abs(left[5]-right[5]), abs(math.remainder(left[6]-right[6], 360)),
                math.dist(left[7:9], right[7:9]), abs(left[9]-right[9]), abs(left[10]-right[10]))
    deltas = [drift(i, j) for i, j in zip(a["context"], b["context"], strict=True)]
    keys = ("clock_s", "camera_cm", "pitch_deg", "yaw_deg", "wind_mps", "gust", "rain")
    return dict(zip(keys, [round(max(c), 4) for c in zip(*deltas)], strict=True))


def read_log(path, route):
    if path.stat().st_size > 64 * 1024 * 1024:
        raise ValueError("Use one bounded capture")
    with path.open(encoding="utf-8-sig", errors="replace") as stream:
        return audit(stream, route)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--route", choices=ROUTES, help="require a completed current Nanite route")
    parser.add_argument("--reference", type=Path, help="compare sampled view and weather against the same route")
    args = parser.parse_args()
    try:
        report = read_log(args.log, args.route)
        if args.reference and not report["deferred"] and not report["findings"]:
            reference = read_log(args.reference, args.route)
            report["max_abs_drift"] = compare_views(reference, report)
        print(json.dumps(report, allow_nan=False, indent=2))
        if report["deferred"]:
            sys.exit(75)
        if report["findings"] or not report["closed"]:
            sys.exit(1)
    except (OSError, ValueError, KeyError, IndexError):
        parser.error("Cannot read a complete, bounded Unreal log")
