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
    r"PAIR_BALANCED|PAIR_RESTORE|GROUND_\w+|ARRIVAL)\b|GENESIS_PAIR (?:joined|PASS)\b|Capture started\. CSV ID:|"
    r"Capture Ended\. Writing CSV|LogExit: Exiting\.|Log file closed,")
SMOKE = re.compile(r"LogLoad: (?:LoadMap:|Took .*seconds to LoadMap|\(Engine Initialization\))|"
                   r"GENESIS_EXPLORER|LogCharacterMovement: VeryVerbose: .*FindFloor:|LogCore: Engine exit requested")
MS = r"(\d{1,7}\.\d{2})"
FLOOR = (r"LogCharacterMovement: VeryVerbose: \[Role:3\] FindFloor: "
         r"(BP_ThirdPersonCharacter_C_\d+) at location X=(-?\d{1,7}\.\d+) "
         r"Y=(-?\d{1,7}\.\d+) Z=(\d{1,7}\.\d+)")
PAIR_FLAGS = "-companiontest -pairaudit -creekpair -expectbalanced -waymarktest -pairedface -winddial -gustdisplay -rainaudit -facecontrols -swelltest -csvgpustats -csvcategories=gpumem"
SMOKE_FLAGS = "-renderoffscreen -benchmark -fps=60 -seconds=4 -resx=1280 -resy=720 -windowed"
BED_FLAGS = ("-nothrottling -facecontrols -waymarktest -creekreview -deterministic -fps=30 -depositbed "
             "-glintsaved -bedfingerprint -wadetest -coastaudio -grovetest -rainaudit -coastshots")
BED_KEY = re.compile(r"GENESIS_(?:EXPLORER|RILL|BED|CHANNEL)\b")
LAYOUT = r"GENESIS_BED_LAYOUT planned=1 patches=263 nodes=68465 fans=132 indices=802788 scratch_bytes=68689"
ARMS = {"control": 1, "normals": 2, "points": 3, "both": 4}


def check(valid):
    if not valid:
        raise ValueError("Unexpected or incomplete B11 evidence")


def identity(lines, mode, *, bed=False, current=False, scratch=None):
    def launch(label):
        matches = [line[len(label):] for line in lines if line.startswith(label)]
        check(len(matches) == 1)
        return matches[0]

    binary = launch("LogInit: ExecutableName: ")
    check(binary in ("UnrealEditor.exe", "UnwrittenLands.exe"))
    check(launch("LogInit: Build Configuration: ") == "Development")
    check(launch("LogInit: Engine Version: ").split("+")[0] == "5.9.0-61469031")
    raw_command = launch("LogInit: Command Line: ")
    command = raw_command.lower()
    check(not any(token in command for token in ("-creeklenspair", "-rillindex", "-glintcontrol",
                                                 "-pipelineaudit", "-pairedmoon", "-cleartrial", "-opaquetrial",
                                                 "-cloudbudget", "-nocloudshadow")))
    smoke = binary == "UnwrittenLands.exe"
    required = SMOKE_FLAGS if smoke else PAIR_FLAGS
    script = "input.+key w" if smoke else "py companion.py"
    flags = command.split()
    experiments = [t for t in flags if t.strip('"').startswith("-arrival")]
    check(scratch is None or (bed and scratch in ARMS))
    check(experiments == ([] if scratch is None else ["-arrival"+scratch]))
    check(not any(f.strip('"').startswith(("-reach", "-budgetprobe", "-creekflowpair", "-cloudprelude",
                                         "-cloudmips", "-soilarm", "-viewaudit")) for f in flags))
    material = None
    if bed:
        check(not smoke and mode in ("verify", "audit") and current)
        water = [v for v in raw_command.split() if "glintsaved" in v.lower()]
        check(water in (["-GlintSaved"], ["-StormGlintSaved"]))
        material = "Storm" if water == ["-StormGlintSaved"] else "Glints"
        required, script = BED_FLAGS.replace("-glintsaved", water[0].lower()), "py creekreview.py"
        allowed = set((required+" -unattended -nosound -meadowaudit -nosplash -nolivecoding -nop4 "
                       "-norestoreopenassets -nosourcecontrol -noautorecompile -groundimmediate -ground"+mode).split())
        if scratch:
            allowed.add("-arrival"+scratch)
        check(all(t in allowed or re.fullmatch(r"-modelcontextprotocolport=\d{1,5}", t)
                  for t in command.replace('-execcmds="py creekreview.py"', '').split() if t.strip('"').startswith("-")))
    trials = [f for f in flags if f.strip('"').startswith(("-ground", "-channel"))]
    if mode:
        check(mode in ("audit", "verify") and trials.count("-ground"+mode) == 1)
        optional = {"-groundimmediate"} if current else {"-groundlayout", "-groundstage"}
        check(len(set(trials)) == len(trials) and set(trials) <= {"-ground"+mode} | optional)
    else:
        check(not trials)
    check(all(flags.count(f) == 1 for f in (required + " -unattended -nosound -meadowaudit").split()))
    check(command.count("-execcmds=") == 1 and f'-execcmds="{script}"' in command)
    check("-game" not in flags and not set(flags).intersection((PAIR_FLAGS if smoke else SMOKE_FLAGS).split()))
    for kind, suffix in (("IoStore container", '.utoc"'), ("Pak file", ".pak'")):
        check(sum(line.startswith("LogPakFile: Display: Mounted " + kind) and
                  "/Content/Paks/UnwrittenLands-Windows" + suffix in line for line in lines) == int(smoke))
    stage = "-groundimmediate" not in trials if current and mode else "-groundstage" in trials
    check(not scratch or stage)
    return smoke, "-groundlayout" in trials, stage, material


def parse(text, *, mode=None, current=False, bed=False, scratch=None):
    check(len(text) <= LIMIT and text.count("\n") < 10000 and "\0" not in text)
    # BedFingerprint exits before the screenshot path. Keep these launches
    # diagnostic only. Never relax the normal timing or actual capture veto.
    screened = re.sub(r'(?<!\S)-CoastShots(?="*\s|"*$)', "", text, flags=re.I) if bed else text
    check(not FAULT.search(screened))
    lines = text.rstrip().splitlines()
    check("GENESIS_CHANNEL_" not in text)
    check(lines and sum(l.startswith("Log file open,") for l in lines) == 1)
    smoke, layout, stage, material = identity(lines, mode, bed=bed, current=current, scratch=scratch)
    check(not re.search(r"GENESIS_(?:RILL_INDEX|PAIR_CONTROL|LENS|PIPELINE)", text, re.I))
    check(text.count("GENESIS_ARRIVAL") == (2 if scratch else 0))
    count = 1 if smoke else 2 if bed else 3
    islands = re.findall(r"GENESIS_ISLAND digest=(65c76b9b|6670f321) ", text)
    check(len(islands) == count and len(set(islands)) == 1)
    recipe = 3 if islands[0] == "65c76b9b" else 4
    check(recipe == 3 or (current and (not bed or material == "Storm")))
    check(text.count("GENESIS_GROUND_") == count*int(bool(mode))*(1+int(layout)))
    check("GENESIS_REACH" not in text and "GENESIS_BANK_PAIR" not in text)
    if current:
        check(text.count("GENESIS_BED_LAYOUT") == (0 if smoke else count))
    # Reject hidden or otherwise unmapped movement probes, including during teardown.
    probes = text.count("FindFloor: ")
    check(probes in (240, 241) if smoke else probes == 0)
    check(probes == text.count("LogCharacterMovement: VeryVerbose: [Role:3] FindFloor: "))
    builds = iter(island_builds(lines))
    events = []
    for line in lines:
        key = KEY.search(line) or (SMOKE.search(line) if smoke else None) or (BED_KEY.search(line) if bed else None)
        if current and "GENESIS_BED_LAYOUT" in line:
            key = re.search("GENESIS_BED_LAYOUT", line)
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
    allocations = {}
    shingles = set()

    def build(role):
        if current and not smoke:
            layout_frame, _, _ = take(LAYOUT)
        frame, _, shingle = take(r"GENESIS_SHINGLE count=(1525|1517|1507)")
        if current:
            check((smoke or frame == layout_frame) and shingle[1] == "1507")
        shingles.add(int(shingle[1]))

        def same(pattern):
            current, _, match = take(pattern)
            check(current == frame)
            return match

        reverse = 301 if current else 309
        creek = milliseconds(same(rf"GENESIS_CREEK length_m=219\.20 vertices=68465 tris=21505 reverse={reverse} ms=" + MS)[1])
        if layout:
            same("GENESIS_GROUND_LAYOUT active=1 patches=263 nodes=68465 fans=132 indices=802788")
        sea = milliseconds(same(r"GENESIS_SEA vertices=81192 triangles=161358 depth_m=5\.00 build_ms=" + MS)[1])
        for batch in ("SM_FirNanite count=7342", "SM_BoulderFit count=3128"):
            same("GENESIS_GROVE " + batch + " placement_ms=" + MS + " register_ms=" + MS)
        same(f"GENESIS_ISLAND digest={islands[0]} vertices=66049 sample_ms=" + MS +
             " collision_ms=" + MS + " total_ms=" + MS)
        item = next(builds, None)
        check(item and len(item["batches"]) == 2)
        batch_ms = sum(b["placement_ms"] + b["register_ms"] for b in item["batches"])
        sample, mesh, total = item["sample_ms"], item["ground_mesh_ms"], item["build_ms"]
        # Creek is inside sample. Only disjoint phases enter the rounding check.
        check(0 < creek <= sample and min(mesh, sea) > 0 and sample + mesh + sea + batch_ms <= total + .05)
        roles[role] = dict(creek_inside_sample_ms=creek, sample_ms=sample, ground_mesh_ms=mesh,
                           combined_ground_ms=round(sample + mesh, 2), ocean_ms=sea, island_total_ms=total)
        if mode == "verify":
            # Digests are compared locally. Verification timings do not qualify.
            key = same(rf"GENESIS_GROUND_CHECK stage={int(stage)} ground=([A-Fa-f0-9]{{40}}) "
                       rf"sea=([A-Fa-f0-9]{{40}}) body={-1 if role == 'preview' else 3}")
            check(key[1] != key[2] and all(len(set(k)) > 1 for k in key.groups()))
            roles[role] = dict(ground=key[1], sea=key[2])
        elif mode == "audit":
            scope = r" scope_ms=(\d{1,7}\.\d{4})" if current else ""
            values = same(rf"GENESIS_GROUND_COST stage={int(stage)} " +
                          "".join(k + r"_ms=(\d{1,7}\.\d{4}) " for k in ("hash", "register", "section", "soil")) +
                          r"body_registered=(-1|[0-3]) body_section=(-1|[0-3]) " +
                          r"bytes_section=(\d{1,10}) bytes_ocean=(\d{1,10}) bytes_populate=(\d{1,10})" + scope)
            key_ms, registration, section, soil = map(float, values.groups()[:4])
            before, after, ground_b, ocean_b, populate_b = map(int, values.groups()[4:9])
            if current:
                elapsed = float(values[10])
                check(elapsed+.0051 >= total)
                roles[role]["scope_ms"] = elapsed
            check(creek + key_ms + registration <= sample + .02)
            check(0 < section <= section + soil <= mesh + .01)
            check(all(0 < b <= (1 << 30) for b in (ground_b, ocean_b, populate_b)))
            if role == "preview":
                check(before == after == -1 and key_ms == registration == 0)
            else:
                check(before >= 0 and after == 3 and min(key_ms, registration) > 0)
            roles[role].update(hash_ms=key_ms, register_ms=registration, section_ms=section,
                               soil_ms=soil, body_registered=before, body_section=after,
                               bytes_section=ground_b, bytes_ocean=ocean_b, bytes_populate=populate_b)
        if scratch:
            receipt = same(rf"GENESIS_ARRIVAL arm={ARMS[scratch]} ocean=81192 " +
                           r"normal_bytes=(\d{1,10}) before_points=(\d{1,10}) after_points=(\d{1,10})")
            normal, before, after = map(int, receipt.groups())
            check(normal == 0 if scratch in ("normals", "both") else 81192*24 <= normal <= (1 << 30))
            check(66049*24 <= before <= (1 << 30))
            check(after == (0 if scratch in ("points", "both") else before))
            if mode == "audit":
                check(before == roles[role]["bytes_populate"] and normal <= roles[role]["bytes_ocean"])
            allocations[role] = dict(normal_bytes=normal, before_points=before, after_points=after)
        return frame

    if bed:
        take(r'Cmd: MAP LOAD FILE=".+/L_Windward\.umap".*')
        check(build("preview") == 0)
        take(r"LogWorld: Bringing World .+/UEDPIE_0_L_Windward\.L_Windward up for play .*")
        game = build("pie_solo")
        pawn, _, _ = take(r"GENESIS_EXPLORER installed pawn=BP_ThirdPersonCharacter_C_\d+ role=3")
        ready, _, _ = take(rf"GENESIS_RILL recipe \(1166, 512\.0, 84\.0, {recipe}\)")
        check(0 < game <= pawn <= ready)
        def at_check(pattern):
            frame, _, match = take(pattern)
            check(frame == ready)
            return match
        at_check(r"GENESIS_RILL reverse=92 width_cm=140\.\.550")
        bed_hash, channel_hash = [at_check("GENESIS_"+tag+r" digest=([a-f0-9]{64})")[1]
                                  for tag in ("BED", "CHANNEL")]
        check(bed_hash != channel_hash and all(len(set(h)) > 1 for h in (bed_hash, channel_hash)))
        at_check("GENESIS_BED PASS")
    elif smoke:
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
    report = dict(recipe=recipe, shingle_count=shingles.pop(), roles=roles, warnings=text.count(": Warning:"))
    if bed:
        report.update(bed=bed_hash, channel=channel_hash, started=events[0][2], scratch=scratch,
                      allocations=allocations, material=material)
    if mode:
        report.update(mode=mode, layout=layout, stage=stage)
    return report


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


def read(path, *, mode=None, current=False, bed=False, scratch=None):
    path = Path(path)
    check(path.is_file() and path.stat().st_size <= LIMIT)
    with path.open("rb") as stream:
        data = stream.read(LIMIT + 1)
    check(len(data) <= LIMIT)
    return parse(data.decode("utf-8-sig"), mode=mode, current=current, bed=bed, scratch=scratch)


def compare(first, second):
    check("mode" not in first and "mode" not in second)
    check(first["recipe"] == second["recipe"])
    check(first["shingle_count"] == second["shingle_count"] and first["roles"].keys().isdisjoint(second["roles"]))
    return dict(recipe=first["recipe"], shingle_count=first["shingle_count"], roles={**first["roles"], **second["roles"]},
                warnings=first["warnings"] + second["warnings"])


def verify(first, second):
    check(first["mode"] == second["mode"] == "verify")
    check(first["recipe"] == second["recipe"] and first.get("material") == second.get("material"))
    check(not first["stage"] and not first["layout"] and (second["stage"] or second["layout"]))
    check(first["shingle_count"] == second["shingle_count"] and first["roles"] == second["roles"])
    return dict(matched=list(first["roles"]), layout=second["layout"], stage=second["stage"],
                warnings=first["warnings"] + second["warnings"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log")
    parser.add_argument("other", nargs="?")
    parser.add_argument("--mode", choices=("audit", "verify"))
    parser.add_argument("--current", action="store_true", help="047+ flow counts and 049 probe format")
    args = parser.parse_args()
    try:
        result = read(args.log, mode=args.mode, current=args.current)
        if args.mode == "verify":
            check(args.other)
            result = verify(result, read(args.other, mode="verify", current=args.current))
        elif args.other:
            check(not args.mode)
            result = compare(result, read(args.other, current=args.current))
        print(json.dumps(result, indent=2, allow_nan=False))
    except (OSError, ValueError, TypeError, KeyError, IndexError):
        parser.error("Incomplete, incompatible or unavailable B11 archives")
