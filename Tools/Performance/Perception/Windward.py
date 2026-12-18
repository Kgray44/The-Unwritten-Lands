"""Observer-only Windward v7 identity. Never substitute for the v5 qualification arm."""
import re

from ..Qualification.Drainage import FOUR, TWO

WORLD = "GENESIS_OBSERVER_WORLD"
DIGEST = "84a44bd3"
# In build order, excluding solo diagnostics (-RockSprayAudit, -CreekReview).
BUILD = (
    r"ROCK_FLOW candidates=1 rate=0\.22997",
    r"DISCHARGE rate_m3_s=0\.22997 sections=685 fit_ms="+FOUR,
    r"BED_LAYOUT planned=1 patches=309 nodes=80321 fans=147 indices=873708 scratch_bytes=68989",
    r"SHINGLE count=1784",
    r"CREEK length_m=238\.48 vertices=80321 tris=30012 reverse=368 ms="+TWO,
    r"DRAINAGE version=7 raw_m=212\.70 trace_ms="+FOUR+" fit_ms="+FOUR+" reaches=166 candidates=776791",
    r"REACH prepared=1 verify=0 mismatches=0 vertices=80321 bytes=9296 walk_ms="+FOUR,
    r"SEA vertices=83339 triangles=165652 depth_m=5\.00 build_ms="+TWO,
    r"GROVE SM_FirNanite count=7666 placement_ms="+TWO+" register_ms="+TWO,
    r"STONES count=3000 vertices=74 tiles=1810 radius_cm=490\.1",
    r"GROVE SM_BoulderFit count=3000 placement_ms="+TWO+" register_ms="+TWO,
    f"ISLAND digest={DIGEST} vertices=66049 sample_ms={TWO} collision_ms={TWO} total_ms={TWO}",
)
ROCK = ("CHANNEL_ROCK x=1.357278255339 y=-18.702580890617 u=-0.983179303915 "
        "v=0.182642975101 a=0.737718562239 b=0.647363395809 top=8.888827049704")
WATERLINE = (BUILD[0], re.escape(ROCK), *BUILD[1:])
TAG = re.compile(r"GENESIS_(?:CHANNEL_ROCK|"+"|".join(sorted({s.split()[0] for s in BUILD})) + r")\b", re.I)
GROVE = "terrain=IslandGround grove=[('SM_BoulderFit', 1784), ('SM_BoulderFit', 3000), ('SM_FirNanite', 7666)]"


def require(ok):
    if not ok:
        raise ValueError("Missing or mixed Windward v7 observer evidence")


def roles(text):
    """Each live observer must identify its world before its first diagnostic."""
    marks = list(re.finditer(WORLD+r"[^\r\n]*", text, re.I))
    bounds = list(re.finditer(r"GENESIS_PERCEPTION\b", text, re.I))
    require(len(marks) == len(bounds) == 2)
    start = text.index("Capture Stop requested")
    for role, mark, bound in zip(("host", "peer"), marks, bounds):
        require(start < mark.start() < bound.start())
        require(mark.group().strip() == f"{WORLD} role={role} recipe=7 digest={DIGEST}")
        require(text.startswith(f"GENESIS_PERCEPTION role={role} ", bound.start()))
        require("GENESIS_TILE_" not in text[start:mark.start()])
        start = bound.end()


def paired(text):
    """Require three complete synchronous builds, then the paired pre-join checks."""
    roles(text)
    before, after = text.split("GENESIS_PAIR joined ")
    require(after.splitlines()[0].endswith(GROVE) and not TAG.search(after))
    require(not re.search(r"GENESIS_(?:RILL|FLOW_AUDIT|OUTLET_GRID)\b|Tracing Screenshot", text))
    rocks = len(re.findall(r"GENESIS_CHANNEL_ROCK", text, re.I))
    require(rocks in (0, 3))
    build = WATERLINE if rocks else BUILD
    records = []
    for line in before.splitlines():
        tag = TAG.search(line)
        if tag:
            frame = re.match(r"^\[[\d.:-]+\]\[ *(\d{1,3})\]", line)
            require(frame and not TAG.search(line, tag.end()))
            if tag[0].upper() == "GENESIS_CHANNEL_ROCK":
                require(line[frame.end():tag.start()] == "LogTemp: Display: ")
            records.append((int(frame[1]), line[tag.start():].strip()))
            require(len(records) <= 3*len(build))
    require(len(records) == 3*len(build))
    for offset in range(0, len(records), len(build)):
        times = []
        for i, pattern in enumerate(build):
            frame, line = records[offset+i]
            match = re.fullmatch("GENESIS_"+pattern, line)
            require(frame == records[offset][0] and match)
            times.extend(map(float, match.groups()))
        discharge, creek, trace, fit, walk, sea, *grove, sample, collision, total = times
        require(min(times) > 0 and discharge+trace+fit+walk <= creek+.006)
        require(creek <= sample+.01 and sample+collision <= total+.015)
    # v7 bank counts are unmeasured. Retain Companion assertions and the
    # independent Pair.bank_receipt bounds, never borrow v5 reverse counts.
    for name in ("SWASH", "CREEK", "BANK"):
        require(text.count(f"GENESIS_{name}_PAIR") == 1)
    swash, = re.finditer(r"GENESIS_SWASH_PAIR PASS wet=(\d{1,2}) dry=(\d{1,2})$", before, re.M)
    wet, dry = map(int, swash.groups())
    require(wet > 0 and dry > 0 and wet+dry == 48)
    require(before.rindex("GENESIS_ISLAND ") < swash.start() <
            before.index("GENESIS_CREEK_PAIR PASS nodes=151 midpoints=132\n") < before.index("GENESIS_BANK_PAIR PASS"))
    return dict(arm="windward_v7_observer", builds_checked=3, rock_records=rocks)
