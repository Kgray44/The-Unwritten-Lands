"""Compare closed B11 Windward Pair and/or Development Smoke logs. No launch or writes."""
import argparse
from datetime import datetime
import json
from pathlib import Path
import re

from Tools.VisitTiming import island_builds, milliseconds


LIMIT = 1 << 20
MAP = "/Game/UnwrittenLands/Worlds/Maps/L_Windward"
FAULT = re.compile(
    r"GENESIS_\w+ (?:FAIL|DEFER|YIELD)|: (?:Error|Fatal):|Ensure condition failed|Fatal error|"
    r"Assertion failed|Traceback \(most recent|GPU crashed|video memory has been exhausted|"
    r"marking job queue overflow|Failed to compile Material|Default Material will be used|"
    r"missing usage flag Nanite|\[VSM\]|Tracing Screenshot|LogScreenshot:|Screenshot (?:saved|taken)|"
    r"\b(?:HighRes)?Shot\b|-\w*shots?\b", re.I)
STAMP = re.compile(r"^\[([\d.:-]+)\]\[\s*(\d{1,3})\]")
KEY = re.compile(
    r"Cmd: MAP LOAD FILE=|LogWorld: Bringing World |IpNetDriver listening |LogNet: Join succeeded:|"
    r"GENESIS_(?:SHINGLE|CREEK|SEA|GROVE|ISLAND|CREEK_PAIR|SWASH_PAIR|RUNOFF_PAIR|"
    r"PAIR_BALANCED|PAIR_RESTORE)\b|GENESIS_PAIR (?:joined|PASS)\b|Capture started\. CSV ID:|"
    r"Capture Ended\. Writing CSV|LogExit: Exiting\.|Log file closed,")
SMOKE = re.compile(r"LogLoad: (?:LoadMap:|Took .*seconds to LoadMap|\(Engine Initialization\))|"
                   r"GENESIS_EXPLORER|LogCharacterMovement: VeryVerbose: .*FindFloor:|LogCore: Engine exit requested")
MS = r"(\d{1,7}\.\d{2})"
FLOOR = (r"LogCharacterMovement: VeryVerbose: \[Role:3\] FindFloor: "
         r"(BP_ThirdPersonCharacter_C_\d+) at location X=(-?\d{1,7}\.\d+) "
         r"Y=(-?\d{1,7}\.\d+) Z=(\d{1,7}\.\d+)")
PAIR_FLAGS = "-companiontest -pairaudit -creekpair -expectbalanced -waymarktest -pairedface -winddial -gustdisplay -rainaudit -facecontrols -swelltest -csvgpustats -csvcategories=gpumem"
SMOKE_FLAGS = "-renderoffscreen -benchmark -fps=60 -seconds=4 -resx=1280 -resy=720 -windowed"


def check(valid):
    if not valid:
        raise ValueError("Unexpected or incomplete B11 evidence")


def identity(lines):
    def launch(label):
        matches = [line[len(label):] for line in lines if line.startswith(label)]
        check(len(matches) == 1)
        return matches[0]

    binary = launch("LogInit: ExecutableName: ")
    check(binary in ("UnrealEditor.exe", "UnwrittenLands.exe"))
    check(launch("LogInit: Build Configuration: ") == "Development")
    check(launch("LogInit: Engine Version: ").split("+")[0] == "5.9.0-61469031")
    command = launch("LogInit: Command Line: ").lower()
    smoke = binary == "UnwrittenLands.exe"
    required = SMOKE_FLAGS if smoke else PAIR_FLAGS
    script = "input.+key w" if smoke else "py companion.py"
    flags = command.split()
    # Keep diagnostic experiments out of uninstrumented comparisons.
    check(not any(f.strip('"').partition("=")[0] in {
        "-groundlayout", "-groundstage", "-groundaudit", "-groundverify",
        "-channelnodes", "-channelflow", "-channelaudit", "-channelverify",
    } for f in flags))
    check(all(flags.count(f) == 1 for f in (required + " -unattended -nosound -meadowaudit").split()))
    check(command.count("-execcmds=") == 1 and f'-execcmds="{script}"' in command)
    check("-game" not in flags and not set(flags).intersection((PAIR_FLAGS if smoke else SMOKE_FLAGS).split()))
    for kind, suffix in (("IoStore container", '.utoc"'), ("Pak file", ".pak'")):
        check(sum(line.startswith("LogPakFile: Display: Mounted " + kind) and
                  "/Content/Paks/UnwrittenLands-Windows" + suffix in line for line in lines) == int(smoke))
    return smoke


def parse(text):
    check(len(text) <= LIMIT and text.count("\n") < 10000 and "\0" not in text and not FAULT.search(text))
    lines = text.rstrip().splitlines()
    check("GENESIS_GROUND_" not in text and "GENESIS_CHANNEL_" not in text)
    check(lines and sum(l.startswith("Log file open,") for l in lines) == 1)
    smoke = identity(lines)
    # Reject hidden or otherwise unmapped movement probes, including during teardown.
    probes = text.count("FindFloor: ")
    check(probes in (240, 241) if smoke else probes == 0)
    check(probes == text.count("LogCharacterMovement: VeryVerbose: [Role:3] FindFloor: "))
    builds = iter(island_builds(lines))
    events = []
    for line in lines:
        key = KEY.search(line) or (SMOKE.search(line) if smoke else None)
        if key:
            stamp = STAMP.match(line)
            check(stamp and len(events) < 360)
            events.append((line[key.start():], int(stamp[2]), datetime.strptime(stamp[1], "%Y.%m.%d-%H.%M.%S:%f")))
    # The phase markers are synchronous. Never join build components across frames.
    check(all(a[2] <= b[2] for a, b in zip(events, events[1:])))
    records = iter(events)

    def take(pattern):
        body, frame, stamp = next(records, ("", None, None))
        match = re.fullmatch(pattern, body)
        check(match)
        return frame, stamp, match

    roles = {}
    shingles = set()

    def build(role):
        frame, _, shingle = take(r"GENESIS_SHINGLE count=(1525|1517|1507)")
        shingles.add(int(shingle[1]))

        def same(pattern):
            current, _, match = take(pattern)
            check(current == frame)
            return match

        creek = milliseconds(same(r"GENESIS_CREEK length_m=219\.20 vertices=68465 tris=21505 reverse=309 ms=" + MS)[1])
        sea = milliseconds(same(r"GENESIS_SEA vertices=81192 triangles=161358 depth_m=5\.00 build_ms=" + MS)[1])
        for batch in ("SM_FirNanite count=7342", "SM_BoulderFit count=3128"):
            same("GENESIS_GROVE " + batch + " placement_ms=" + MS + " register_ms=" + MS)
        same("GENESIS_ISLAND digest=65c76b9b vertices=66049 sample_ms=" + MS +
             " collision_ms=" + MS + " total_ms=" + MS)
        item = next(builds, None)
        check(item and len(item["batches"]) == 2)
        batch_ms = sum(b["placement_ms"] + b["register_ms"] for b in item["batches"])
        sample, mesh, total = item["sample_ms"], item["ground_mesh_ms"], item["build_ms"]
        # Creek is inside sample. Only disjoint phases enter the rounding check.
        check(0 < creek <= sample and min(mesh, sea) > 0 and sample + mesh + sea + batch_ms <= total + .05)
        roles[role] = dict(creek_inside_sample_ms=creek, sample_ms=sample, ground_mesh_ms=mesh,
                           combined_ground_ms=round(sample + mesh, 2), island_total_ms=total)
        return frame

    if smoke:
        take(r"LogLoad: LoadMap: " + MAP + r"(?:\?.*)?")
        take(r"LogWorld: Bringing World " + MAP + r"\.L_Windward up for play .*")
        check(build("packaged_development") == 0)
        _, _, pawn = take(r"GENESIS_EXPLORER installed pawn=(BP_ThirdPersonCharacter_C_\d+) role=3")
        motion(take, pawn[1], probes)
    else:
        take(r'Cmd: MAP LOAD FILE=".+/L_Windward\.umap".*')
        preview = build("preview")
        take(r"LogWorld: Bringing World .+/UEDPIE_0_L_Windward\.L_Windward up for play .*")
        take(r"IpNetDriver listening on port \d+")
        host = build("pie_host")
        take(r"LogWorld: Bringing World .+/UEDPIE_1_L_Windward\.L_Windward up for play .*")
        take(r"LogNet: Join succeeded: .+")
        peer = build("pie_peer")
        check(preview == 0 < host < peer and len(shingles) == 1)
        take(r"GENESIS_PAIR_BALANCED settings=\[2, 2, 2, 2, 2\]")
        take(r"GENESIS_SWASH_PAIR PASS wet=27 dry=21")
        take(r"GENESIS_CREEK_PAIR PASS nodes=152 midpoints=133")
        inventory = [("SM_BoulderFit", next(iter(shingles))), ("SM_BoulderFit", 3128), ("SM_FirNanite", 7342)]
        take(r"GENESIS_PAIR joined host=2 peer=2 local=True remote=True elapsed_s=\d+\.\d+ "
             r"terrain=IslandGround grove=" + re.escape(str(inventory)))
        take(r"Capture started\. CSV ID: [a-fA-F0-9]{32}")
        take(r"GENESIS_RUNOFF_PAIR PASS depth_cm=17\.\d+")
        take("GENESIS_PAIR PASS local listen server and remote client")
        take(r"GENESIS_PAIR_RESTORE original=(\[\d(?:, \d){4}\]) restored=\1")
        take(r"Capture Ended\. Writing CSV to file : .+")
    take(r"LogExit: Exiting\.")
    take(r"Log file closed, \d\d/\d\d/\d\d \d\d:\d\d:\d\d")
    check(next(records, None) is None and next(builds, None) is None and lines[-1].endswith(events[-1][0]))
    return dict(shingle_count=shingles.pop(), roles=roles, warnings=text.count(": Warning:"))


def motion(take, pawn, probes):
    # All five closed 4 s smokes have 240 pre-exit samples. Frames can
    # repeat or skip in the log, so avoid equating sample index with frame.
    def floor():
        frame, _, point = take(FLOOR)
        check(point[1] == pawn and float(point[4]) > 0)
        return frame, float(point[2])

    first, origin = floor()
    check(first == 0)
    take(r"LogLoad: Took \d+\.\d+ seconds to LoadMap\(" + MAP + r"\)")
    take(r"LogLoad: \(Engine Initialization\) Total time: \d+\.\d+ seconds")
    for _ in range(239):
        current, position = floor()
        check(first <= current < 240)
        first = current
    check(position - origin > 150)
    quit_frame, _, _ = take(r"LogCore: Engine exit requested \(reason: Win RequestExit\)")
    check(quit_frame == 240)
    # UE requests exit before its last fixed tick. Exclude that one optional
    # same-frame probe from movement. No later or second probe is permitted.
    if probes == 241:
        check(floor()[0] == quit_frame)
    take(r"LogCore: Engine exit requested \(reason: EngineExit\(\) was called.*\)")


def read(path):
    path = Path(path)
    check(path.is_file() and path.stat().st_size <= LIMIT)
    with path.open("rb") as stream:
        data = stream.read(LIMIT + 1)
    check(len(data) <= LIMIT)
    return parse(data.decode("utf-8-sig"))


def compare(first, second):
    check(first["shingle_count"] == second["shingle_count"] and first["roles"].keys().isdisjoint(second["roles"]))
    return dict(shingle_count=first["shingle_count"], roles={**first["roles"], **second["roles"]},
                warnings=first["warnings"] + second["warnings"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log")
    parser.add_argument("other", nargs="?")
    args = parser.parse_args()
    try:
        result = read(args.log)
        if args.other:
            result = compare(result, read(args.other))
        print(json.dumps(result, indent=2, allow_nan=False))
    except (OSError, ValueError, TypeError, KeyError, IndexError):
        parser.error("Incomplete, incompatible or unavailable B11 archives")
