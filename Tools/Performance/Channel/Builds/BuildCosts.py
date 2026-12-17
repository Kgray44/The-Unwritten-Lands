"""Read one closed Companion Windward log. Report build occurrences in lifecycle order.

Creek work is inside sample_ms. Ground mesh, sea and both grove operations
are also already in the inclusive build_ms. No frame timings or private IDs.
"""
import argparse
import json
from pathlib import Path
import re

from Tools.VisitTiming import milliseconds

LIMIT = 2 << 20
FLAGS = "-unattended -companiontest -pairaudit -creekpair -expectbalanced -waymarktest".split()
FAULT = re.compile(
    r"GENESIS_\w+ (?:FAIL|DEFER|YIELD)|: (?:Error|Fatal):|Ensure condition failed|Fatal error|"
    r"Assertion failed|Traceback \(most recent|GPU crashed|video memory has been exhausted|"
    r"marking job queue overflow|Failed to compile Material|Default Material will be used|"
    r"missing usage flag Nanite|Tracing Screenshot|LogScreenshot:|Screenshot (?:saved|taken)|"
    r"Cmd: (?:HighRes)?Shot\b|-\w*shots?\b", re.I)
KEY = re.compile(
    r"LogInit: Command Line:|Cmd: MAP LOAD FILE=|LogWorld: Bringing World |IpNetDriver listening |"
    r"LogNet: Join succeeded:|GENESIS_(?:SHINGLE|CREEK|SEA|GROVE|ISLAND|CREEK_PAIR|SWASH_PAIR|"
    r"RUNOFF_PAIR|PAIR_BALANCED|PAIR_RESTORE)\b|GENESIS_PAIR (?:joined|PASS)\b|"
    r"Capture started\. CSV ID:|Capture Ended\. Writing CSV|LogExit: Exiting\.|Log file closed,")
MS = r"(\d{1,7}\.\d{2})"
COUNT = r"([1-9]\d{0,7})"
FRAME = re.compile(r"\]\[\s*(\d{1,3})\]LogTemp: Display: GENESIS_(?:SHINGLE|CREEK|SEA|GROVE|ISLAND)\b")


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def parse(text):
    require(len(text) <= LIMIT and not FAULT.search(text), "Oversize, fault, screenshot or yield")
    # Each synchronous Build emits six records in the same engine frame.
    frames = list(map(int, FRAME.findall(text)))
    require(len(frames) == 18 and frames[0] < frames[6] < frames[12] and
            all(len(set(frames[i:i+6])) == 1 for i in (0, 6, 12)), "Ambiguous build frames")
    events = (line[m.start():] for line in text.splitlines() if (m := KEY.search(line)))

    def take(pattern):
        found = re.fullmatch(pattern, next(events, ""))
        require(found, "Incomplete, ambiguous or reordered build evidence")
        return found.groups()

    def grove(mesh):
        count, placement, register = take("GENESIS_GROVE " + mesh + " count=" + COUNT +
                                          " placement_ms=" + MS + " register_ms=" + MS)
        return dict(count=int(count), placement_ms=milliseconds(placement), register_ms=milliseconds(register))

    def build():
        shingle, = take("GENESIS_SHINGLE count=" + COUNT)
        length, vertices, triangles, reverse, creek = take(
            "GENESIS_CREEK length_m=" + MS + " vertices=" + COUNT + " tris=" + COUNT +
            " reverse=" + COUNT + " ms=" + MS)
        water, faces, depth, sea = take("GENESIS_SEA vertices=" + COUNT + " triangles=" + COUNT +
                                       " depth_m=" + MS + " build_ms=" + MS)
        fir, rock = grove("SM_FirNanite"), grove("SM_BoulderFit")
        digest, grid, sample, mesh, total = take(
            r"GENESIS_ISLAND digest=([a-fA-F0-9]{8}) vertices=" + COUNT +
            " sample_ms=" + MS + " collision_ms=" + MS + " total_ms=" + MS)
        creek, sea, sample, mesh, total = map(milliseconds, (creek, sea, sample, mesh, total))
        # Only disjoint subintervals enter this check. Allow rounding to 0.01 ms.
        batches = sum(item["placement_ms"] + item["register_ms"] for item in (fir, rock))
        require(0 < creek <= sample and min(mesh, sea, total) > 0 and
                sample + mesh + sea + batches <= total + .05, "Inconsistent nested clocks")
        shape = dict(shingle=int(shingle), fir=fir["count"], rock=rock["count"], lattice_vertices=int(grid),
                     creek_m=float(length), creek_vertices=int(vertices), creek_triangles=int(triangles),
                     reverse=int(reverse), sea_vertices=int(water), sea_triangles=int(faces), sea_depth_m=float(depth))
        require(shape["lattice_vertices"] == 66049 and min(shape.values()) > 0, "Unexpected island geometry")
        return (digest, shape), dict(build_ms=total, sample_ms=sample, creek_inside_sample_ms=creek,
                                    ground_mesh_ms=mesh, sea_ms=sea, fir=fir, rock=rock)

    command, = take(r"LogInit: Command Line: (.+)")
    switches = command.lower().split()
    require(all(switches.count(f) == 1 for f in FLAGS) and '-execcmds="py companion.py"' in command.lower(),
            "Unexpected Companion flags")
    take(r'Cmd: MAP LOAD FILE=".+/L_Windward\.umap".*')
    identity, preview = build()
    take(r"LogWorld: Bringing World .+/UEDPIE_0_L_Windward\.L_Windward up for play .*")
    take(r"IpNetDriver listening on port \d+")
    host_identity, host = build()
    take(r"LogWorld: Bringing World .+/UEDPIE_1_L_Windward\.L_Windward up for play .*")
    take(r"LogNet: Join succeeded: .+")
    peer_identity, peer = build()
    require(identity == host_identity == peer_identity, "Geometry differs across occurrences")
    shape = identity[1]
    take(r"GENESIS_PAIR_BALANCED settings=\[2, 2, 2, 2, 2\]")
    wet, dry = take("GENESIS_SWASH_PAIR PASS wet=" + COUNT + " dry=" + COUNT)
    nodes, mid = take("GENESIS_CREEK_PAIR PASS nodes=" + COUNT + " midpoints=" + COUNT)
    require(int(wet) + int(dry) == 48 and 10 <= int(mid) < int(nodes), "Invalid water checks")
    # Shingle and rock use the same asset. Keep both counts and verify the sorted join inventory.
    batches = sorted([("SM_BoulderFit", shape["shingle"]), ("SM_BoulderFit", shape["rock"]),
                      ("SM_FirNanite", shape["fir"])])
    take(r"GENESIS_PAIR joined host=2 peer=2 local=True remote=True elapsed_s=\d+\.\d+ "
         r"terrain=IslandGround grove=" + re.escape(str(batches)))
    take(r"Capture started\. CSV ID: [a-fA-F0-9]{32}")
    runoff, = take(r"GENESIS_RUNOFF_PAIR PASS depth_cm=(\d+\.\d+)")
    require(0 < float(runoff) < 65, "Invalid runoff")
    take("GENESIS_PAIR PASS local listen server and remote client")
    take(r"GENESIS_PAIR_RESTORE original=(\[\d(?:, \d){4}\]) restored=\1")
    take(r"Capture Ended\. Writing CSV to file : .+")
    take(r"LogExit: Exiting\.")
    close, = take(r"(Log file closed, .+)")
    require(next(events, None) is None and text.rstrip().endswith(close), "Data after log closure")
    return dict(common_geometry=shape, preview=preview, host=host, peer=peer,
                creek_nodes=int(nodes), creek_midpoints=int(mid), warnings=text.count(": Warning:"))


def read(log):
    path = Path(log)
    require(path.is_file() and path.stat().st_size <= LIMIT, "Expected a bounded log")
    with path.open("rb") as stream:
        raw = stream.read(LIMIT + 1)
    require(len(raw) <= LIMIT, "Log grew beyond limit")
    return parse(raw.decode("utf-8-sig", errors="replace"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(read(args.log), indent=2, allow_nan=False))
    except (ValueError, OSError):
        parser.error("Unavailable, ambiguous or incomplete Windward build evidence")
