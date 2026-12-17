"""Read one completed Windward startup. Never launch, write caches or infer B01/B02."""
import argparse
from collections import Counter
from datetime import datetime
import json
import math
from pathlib import Path
import re

from Tools.Performance.Qualification import Capture
from Tools.VisitTiming import milliseconds


STAMP = re.compile(r"^\[([\d.:-]+)\]\[\s*(\d+)\](.*)")
MAP = "/Game/UnwrittenLands/Worlds/Maps/L_Windward"
FLOOR = re.compile(r"FindFloor: (BP_ThirdPersonCharacter_C_\d+) at location X=([-\d.]+) Y=[-\d.]+ Z=([-\d.]+)")
NEW = re.compile(r"Encountered a new (graphics|compute) PSO: (\d+) \(PSOPrecacheState: "
                 r"(Missed|Too Late|Precached|Precaching|Not Supported|Untracked|Unknown)\)")
HITCH = re.compile(r"Encountered (\d+) PSO creation hitches so far \((\d+) graphics, (\d+) compute\). "
                   r"(\d+) of them were precached")
WAIT = re.compile(r"Waited for PSO creation for ([\d.]+)ms")
DISABLED = re.compile(r"Not using .*pipeline state disk cache per r\.D3D12\.PSO\.((?:DriverOptimized)?DiskCache)=0\b")


class Deferred(Exception):
    pass


def scan(lines, *, observer=None):
    startup = getattr(observer, "startup", None)
    markers = {}
    facts = {}
    flags = set()
    cache_errors = 0
    disabled = set()
    forward = None
    errors = set()
    movement = []
    quit_frame = None
    final_tick_probe = None
    slate_destroyed = 0
    warnings_in_band = 0
    actor = None
    encounters = Counter()
    missed = set()
    thresholds = {}
    milestones = {}
    skew = 0
    regions = ("before_probe_motion", "after_probe_motion", "shutdown")
    closed = False

    def mark(key, stamp):
        if key in markers:
            raise ValueError("Expected a single arrival")
        markers[key] = stamp

    for line in lines:
        if "GENESIS_REVIEW YIELD" in line or "DEFER player" in line:
            raise Deferred
        Capture.exclude_staging(line)
        if closed and line.strip():
            raise ValueError("Data after log close")
        if line.startswith("LogInit: Command Line:"):
            if forward is not None or Capture.SHOT.search(line):
                raise ValueError("Multiple launches or screenshots")
            if observer is not None:
                observer.command(line.rstrip())
            tokens = {t.lower() for t in line.split()}
            flags = tokens & {"-game", "-renderoffscreen", "-benchmark", "-nosound", "-wayfinderprofile"}
            forward = bool(re.search(r'-ExecCmds="?Input\.\+key W(?=["\s]|$)', line, re.I))
        if m := re.match(r"LogInit: ExecutableName: (UnrealEditor|UnwrittenLands)\.exe\b", line):
            facts["binary"] = m[1]
        if m := re.match(r"LogInit: Build Configuration: (Development|Shipping)\b", line):
            facts["configuration"] = m[1]
        if m := re.match(r"LogInit: Engine Version: (5\.9\.\d+-\d+)", line):
            facts["engine"] = m[1]
        for failure, reason in (("could not find a clear landing", "landing"), ("Fatal error:", "fatal"),
                                ("Ensure condition failed:", "ensure"), ("LogPython: Error:", "script"),
                                ("Default Material will be used", "material"), ("Failed to compile Material", "shader"),
                                ("Video memory has been exhausted", "memory"), ("[VSM]", "vsm")):
            if failure in line:
                errors.add(reason)
        m = STAMP.match(line)
        if not m:
            continue
        stamp = datetime.strptime(m[1], "%Y.%m.%d-%H.%M.%S:%f")
        frame, body = int(m[2]), m[3]
        if body.startswith("LogLoad: LoadMap: " + MAP):
            mark("load", stamp)
        elif "GENESIS_ISLAND digest=" in body:
            mark("island", stamp)
        elif "GENESIS_EXPLORER installed pawn=" in body:
            mark("character", stamp)
        elif "LogLoad: Took " in body and "seconds to LoadMap(" + MAP + ")" in body:
            mark("loaded", stamp)
            facts["load_map_ms"] = round(milliseconds(body.split()[2])*1000, 3)
        elif "LogLoad: (Engine Initialization) Total time:" in body:
            mark("init", stamp)
            facts["engine_init_s"] = milliseconds(body.split()[-2])
        elif "LogCore: Engine exit requested" in body:
            if "quit" not in markers:
                quit_frame = frame
            markers.setdefault("quit", stamp)
        elif "LogExit: Exiting." in body:
            mark("exit", stamp)
        elif "quit" in markers and body.startswith("LogSlate: Slate User Destroyed."):
            slate_destroyed += 1
            markers.setdefault("slate", stamp)
        elif "quit" in markers and body.startswith("LogExit: Preparing to exit."):
            mark("pre_exit", stamp)
        elif body.startswith("Log file closed,"):
            mark("closed", stamp)
            closed = True
        elif "WAYFINDER transition=0 " in body:
            mark("menu_probe", stamp)
        elif "GENESIS_CREEK length_m=" in body:
            facts["creek_inside_sample_ms"] = milliseconds(body.rsplit(" ms=", 1)[1])
        elif "GENESIS_SEA vertices=" in body:
            facts["sea_ms"] = milliseconds(body.rsplit(" build_ms=", 1)[1])
        elif "LogCharacterMovement:" in body and (floor := FLOOR.search(body)):
            if actor and actor != floor[1]:
                raise ValueError("Ambiguous floor probes")
            actor = floor[1]
            x, z = map(float, floor.group(2, 3))
            if not math.isfinite(x) or not math.isfinite(z) or z <= 0 or len(movement) >= 65536:
                raise ValueError("Invalid or excessive floor probes")
            # The fixed-frame benchmark requests exit as its final tick begins.
            # The final FindFloor can cross a millisecond boundary. It must
            # never complete the movement gate or supply the first motion time.
            if quit_frame is not None:
                if (not forward or "-benchmark" not in flags or frame != quit_frame or not movement
                        or final_tick_probe is not None or stamp < markers["quit"] or "exit" in markers):
                    raise ValueError("Unexpected shutdown floor probe")
                final_tick_probe = dict(dx_cm=round(x-movement[0], 3),
                                        after_request_ms=round((stamp-markers["quit"]).total_seconds()*1000, 3))
                continue
            if not movement:
                mark("floor", stamp)
            elif x-movement[0] > .5:
                markers.setdefault("motion", stamp)
            movement.append(x)

        region = regions[2 if "quit" in markers else int("motion" in markers)]
        if not forward and "quit" not in markers:
            region = "unphased_before_exit"
        if startup is not None and region != "shutdown":
            startup(frame, stamp, body, region, initialized="init" in markers)
        if event := NEW.search(body):
            # A logged encounter is neither an exhaustive miss count nor a frame hitch.
            kind, key, state = event.groups()
            encounters[kind + "/" + state] += 1
            if state == "Missed" and region != "shutdown":
                missed.add((kind, key))
                if observer is not None:
                    observer.miss(kind, key, frame, stamp, region)
        if wait := WAIT.search(body):
            # D3D12 doubles the warning threshold within a single outstanding wait.
            thresholds[region] = max(milliseconds(wait[1]), thresholds.get(region, 0.))
            if "slate" in markers and "pre_exit" not in markers and body.startswith("LogD3D12RHI:"):
                markers.setdefault("first_warning", stamp)
                warnings_in_band += 1
        if hitch := HITCH.search(body):
            total, graphics, compute, precached = map(int, hitch.groups())
            # UE reads these atomics separately every 50 runtime creation hitches.
            skew += graphics + compute != total
            if total > milestones.get(region, {}).get("at_least", 0):
                milestones[region] = dict(at_least=total, graphics=graphics, compute=compute,
                                          precached=precached, logged_frame=frame)
        if "Could not open FPipelineCacheFile:" in body and ".stable.upipelinecache" in body:
            cache_errors += 1
        if cache := DISABLED.search(body):
            disabled.add(cache[1])

    if errors:
        raise ValueError("Unusable arrival: " + ", ".join(sorted(errors)))
    if forward is None or not all(k in facts for k in ("binary", "configuration", "engine")):
        raise ValueError("Missing UE 5.9 launch identity")
    editor = facts["binary"] == "UnrealEditor"
    if editor != ("-game" in flags):
        raise ValueError("Use standalone editor-game or packaged log")
    order = ("load", "island", "character", "loaded", "init", "quit", "exit", "closed")
    if not all(k in markers for k in order) or any(markers[a] > markers[b] for a, b in zip(order, order[1:])):
        raise ValueError("Missing or unordered arrival and exit markers")
    if forward and (len(movement) <= 30 or movement[-1]-movement[0] <= 150 or "motion" not in markers):
        raise ValueError("Incomplete forward movement probe")
    if "-wayfinderprofile" in flags and "menu_probe" not in markers:
        raise ValueError("Missing first menu probe")
    if "floor" in markers and not markers["character"] <= markers["floor"] <= markers["quit"]:
        raise ValueError("Invalid floor probe time")
    if any(k in markers and not markers["init"] <= markers[k] <= markers["quit"] for k in ("motion", "menu_probe")):
        raise ValueError("Invalid post-init marker time")

    def delta(a, b):
        return round((markers[b]-markers[a]).total_seconds()*1000, 3) if b in markers else None

    # Optional log boundaries, never assume the entire gap is a PSO wait.
    band = None
    if (slate_destroyed == 1 and "pre_exit" in markers
            and markers["quit"] <= markers["slate"] <= markers.get("first_warning", markers["pre_exit"])
            <= markers["pre_exit"] <= markers["exit"]):
        band = dict(request_to_slate_ms=delta("quit", "slate"),
                    slate_to_pre_exit_ms=delta("slate", "pre_exit"),
                    slate_to_first_pso_warning_ms=delta("slate", "first_warning"),
                    pso_warning_messages=warnings_in_band,
                    pre_exit_to_log_exit_ms=delta("pre_exit", "exit"))

    report = dict(schema=1, **facts, flags=sorted(flags), injected_forward=forward,
                  cache_state=None, control_ms=None, qualification="NOT RUN",
                  island_to_character_ms=delta("island", "character"),
                  load_end_to_init_ms=delta("loaded", "init"),
                  init_to_first_forward_probe_ms=delta("init", "motion"),
                  init_to_menu_probe_ms=delta("init", "menu_probe"),
                  shutdown_ms=delta("quit", "exit"), shutdown_log_intervals=band,
                  floor_probes=len(movement), final_tick_probe=final_tick_probe,
                  final_dx_cm=round(movement[-1]-movement[0], 3) if movement else None,
                  pso=dict(stable_cache_open_errors=cache_errors, disabled_d3d12_caches=sorted(disabled) or None,
                           new_pso_messages=dict(encounters) or None,
                           runtime_creation_milestones=milestones or None, skewed_splits=skew if milestones else None,
                           max_logged_wait_threshold_ms=thresholds or None))
    if observer is not None:
        observer.finish(markers)
    return report, missed


def replay(path, *, observer=None):
    if path.stat().st_size > 16 << 20:
        raise ValueError("Use one bounded startup log")
    with path.open(encoding="utf-8-sig", errors="replace") as stream:
        report, missed = scan(stream, observer=observer)
    build, = Capture.builds(path)
    report["island"] = build
    return report, missed


def audit(path, reference=None):
    report, missed = replay(path)
    if reference:
        other, previous = replay(reference)
        if any(report[k] != other[k] for k in ("engine", "binary", "configuration", "flags", "injected_forward")):
            raise ValueError("Different revisions of engine, run modes or probes")
        # Local hash recurrence is a lead for Core, not stable shader identity.
        report["repeated_miss_hashes_before_exit"] = (
            {kind: sum(k == kind for k, _ in (missed & previous)) for kind in ("graphics", "compute")}
            if missed and previous else None)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--reference", type=Path, help="count recurring logged Missed hashes")
    args = parser.parse_args()
    try:
        print(json.dumps(audit(args.log, args.reference), allow_nan=False, indent=2))
    except Deferred:
        print('{"qualification":"NOT RUN","deferred":true}')
        raise SystemExit(75)
    except (ValueError, OSError, KeyError, IndexError, OverflowError):
        parser.error("Incomplete, incompatible, failed or inaccessible local capture")
