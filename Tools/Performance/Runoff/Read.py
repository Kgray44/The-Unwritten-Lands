"""Inspect one closed Windward paired editor log. Build and container evidence only."""
import argparse
import json
from pathlib import Path
import re

ARMS = ("baseline", "stock", "reserve", "verify", "pages")
ROLES = ("preview", "host", "peer")
VERSION = {"65c76b9b": 3, "6670f321": 4}
NODES = 68465
LIMIT = NODES*24
BAD = re.compile(r'GENESIS_\w+ (?:FAIL|DEFER|YIELD)|: (?:Error|Fatal):|Ensure condition failed|'
                 r'Fatal error|Assertion failed|Traceback \(most recent|GPU crashed|video memory has been exhausted|'
                 r'marking job queue overflow|\[VSM\]|Default Material will be used|Failed to compile Material|'
                 r'LogScreenshot:|Tracing Screenshot|Screenshot (?:saved|taken)|\b(?:HighRes)?Shot\b|-\w*shots?\b|'
                 r'GENESIS_(?:REACH|BANK_PAIR|PAIR_CONTROL|ARRIVAL|GROUND_|PIPELINE|LENS|SHADOW_PULSE)', re.I)
RECORD = re.compile(r'GENESIS_RILL_INDEX arm=([1-4]) nodes=68465 before=(\d{1,10}) map=(\d{1,10}) '
                    r'capacity=(\d{1,8}) compact=([01]) pages=(\d{1,6}) entries=(\d{1,8}) stride=(\d{1,6}) '
                    r'payload=(\d{1,10}) allocated=(\d{1,10}) checked=(\d{1,7})')
MARKERS = re.compile(r'GENESIS_(?:RILL_INDEX|BED_LAYOUT|SHINGLE|CREEK |ISLAND |PAIR joined|PAIR PASS)|'
                     r'LogWorld: Bringing World |Capture started\. CSV ID:|Capture Ended\. Writing CSV|'
                     r'LogExit: Exiting\.|Log file closed,')
STAMP = re.compile(r'^\[[\d.:-]+\]\[\s*(\d{1,3})\]')


def require(condition):
    if not condition:
        raise ValueError("Missing or inconsistent creek index evidence")


def control(command, arm):
    require(arm in ARMS)
    require(not any(t in command.lower() for t in ("-creeklenspair", "-cloudshadowpulse")))
    flags = [s.lower().strip('"') for s in command.split()]
    selectors = [s for s in flags if "-rillindex" in s]
    require(selectors == ([] if arm == "baseline" else ["-rillindex"+arm]))
    require(not any(f.startswith(("-ground", "-arrival", "-reach", "-glintcontrol", "-creekflow",
                                  "-channel", "-viewaudit", "-soilarm", "-cloudmips", "-cloudprelude",
                                  "-pipelineaudit", "-budgetprobe", "-nocloudshadow", "-cloudbudget"))
                    for f in flags))


def memory(line, arm):
    match = RECORD.fullmatch(line)
    require(match)
    mode, before, retained, capacity, compact, pages, entries, stride, payload, allocated, checked = map(int, match.groups())
    require(ARMS[mode] == arm and stride == 1040)
    if arm == "pages":
        require(retained == capacity == 0)
    else:
        require(capacity >= NODES and retained >= capacity*24)
    if arm in ("verify", "pages"):
        require(pages == 1195 and entries == 2247)
        require(payload == pages*stride+entries*2 and payload <= allocated <= LIMIT)
    else:
        require(pages == entries == payload == allocated == 0)
    require(checked == (NODES if arm == "verify" else 0))
    return dict(map_before_bytes=before, map_bytes=retained, capacity=capacity, compact=bool(compact),
                pages=pages, directory_entries=entries, page_payload_bytes=payload,
                page_storage_bytes=allocated, mirrored_points=checked)


def parse(text, arm):
    require(0 < len(text) <= 2 << 20 and "\0" not in text and not BAD.search(text))
    lines = text.rstrip().splitlines()
    require(len(lines) <= 15000)
    for prefix, value in (("ExecutableName", "UnrealEditor.exe"), ("Build Configuration", "Development")):
        require([s for s in lines if s.startswith("LogInit: "+prefix+":")] == ["LogInit: "+prefix+": "+value])
    require(sum(s.startswith("LogInit: Engine Version: 5.9.0-61469031+") for s in lines) == 1)
    command, = [s for s in lines if s.startswith("LogInit: Command Line: ")]
    control(command, arm)
    required = "-unattended -companiontest -creekpair -pairaudit -pairedface -expectbalanced -rainaudit".split()
    require(all(command.lower().split().count(flag) == 1 for flag in required))
    require(text.count("GENESIS_RILL_INDEX") == (0 if arm == "baseline" else 3))
    require(text.count("GENESIS_SWASH_PAIR PASS wet=27 dry=21") == 1)
    require(text.count("GENESIS_CREEK_PAIR PASS nodes=152 midpoints=133") == 1)
    require(text.count("GENESIS_RUNOFF_PAIR PASS") == 1)
    selected = iter((s[:m.start()], s[m.start():]) for s in lines if (m := MARKERS.search(s)))

    def take(pattern, frame=None):
        prefix, body = next(selected, ("", ""))
        match = re.fullmatch(pattern, body)
        at = STAMP.match(prefix)
        require(match and at and (frame is None or int(at[1]) == frame))
        return int(at[1]), match

    roles = {}
    versions = set()
    for i, role in enumerate(ROLES):
        if i:
            take(r"LogWorld: Bringing World .*/UEDPIE_"+str(i-1)+r"_L_Windward\.L_Windward up for play .*")
        frame = result = None
        if arm != "baseline":
            frame, m = take(RECORD)
            result = memory(m[0], arm)
        frame, _ = take(r"GENESIS_BED_LAYOUT planned=1 patches=263 nodes=68465 fans=132 indices=802788 scratch_bytes=68689", frame)
        take("GENESIS_SHINGLE count=1507", frame)
        _, creek = take(r"GENESIS_CREEK length_m=219\.20 vertices=68465 tris=21505 reverse=301 ms=(\d{1,7}\.\d{2})", frame)
        _, build = take(r"GENESIS_ISLAND digest=(65c76b9b|6670f321) vertices=66049 sample_ms=\d+\.\d+ collision_ms=\d+\.\d+ total_ms=(\d{1,7}\.\d{2})", frame)
        versions.add(VERSION[build[1]])
        require(0 < float(creek[1]) <= float(build[2]))
        roles[role] = dict(storage=result, creek_ms=None if arm == "verify" else float(creek[1]),
                           island_ms=None if arm == "verify" else float(build[2]))
    require(len(versions) == 1)
    take(r"GENESIS_PAIR joined host=2 peer=2 local=True remote=True .*")
    take(r"Capture started\. CSV ID: [a-fA-F0-9]{32}.*")
    take(r"GENESIS_PAIR PASS local listen server and remote client.*")
    take(r"Capture Ended\. Writing CSV.*")
    take(r"LogExit: Exiting\.")
    take("Log file closed,.*")
    require(next(selected, None) is None and "Log file closed," in lines[-1])
    return dict(schema=1, arm=arm, recipe=versions.pop(), roles=roles, qualification="NOT RUN")


def read(path, arm):
    require(path.stat().st_size <= 2 << 20)
    return parse(path.read_text(encoding="utf-8-sig", errors="replace"), arm)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("--arm", required=True, choices=ARMS)
    args = cli.parse_args()
    try:
        print(json.dumps(read(args.log, args.arm), indent=2, allow_nan=False))
    except (ValueError, OSError, IndexError, OverflowError):
        cli.error("Expected an independent completed Windward paired editor route")
