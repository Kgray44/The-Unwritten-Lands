"""Read a single WaymarkTest PIE log without launching Unreal or opening saves.

    python Tools/VisitTiming.py Saved/Logs/UnwrittenLands.log

Wall time spans a scripted action through the corresponding HUD notice. Earlier
includes the B input dispatch. A build's total excludes teardown and teleport.
Grove counts describe generated instances, not retained objects or memory usage.
"""

import argparse
from datetime import datetime
import json
from pathlib import Path
import re


def visits(lines):
    steps = {2: "save", 3: "new", 4: "earlier", 6: "continue"}
    rows = []
    builds = []
    grove = {}
    seen = {}
    warnings = []
    active = None
    expected = 0
    passed = False
    for line in lines:
        match = re.match(r"^\[([\d.:-]+)\].*?(WAYMARK_STEP|GENESIS_\w+) (.*)", line)
        if not match:
            continue
        stamp, event, body = match.groups()
        if event == "WAYMARK_STEP":
            phase = int(body.split()[0])
            if phase != expected:
                raise ValueError("Expected one ordered WaymarkTest sequence")
            expected += 1
            if phase in steps:
                if active is not None:
                    raise ValueError("Missing action notice")
                active = steps[phase]
                start = datetime.strptime(stamp, "%Y.%m.%d-%H.%M.%S:%f")
        elif event == "GENESIS_WAYMARK":
            if not body.startswith("PASS "):
                raise ValueError("WaymarkTest failed")
            passed = True
        elif event == "GENESIS_GROVE":
            name, count = body.split(" count=")
            grove[name] = int(count.split()[0])
        elif event == "GENESIS_ISLAND":
            fields = dict(item.split("=", 1) for item in body.split() if "=" in item)
            digest = fields["digest"]
            sizes = (int(fields["vertices"]), grove)
            if seen.setdefault(digest, sizes) != sizes:
                warnings.append(f"Vertex or grove counts changed for {digest}")
            # Clear the counts after every build, including preview and startup.
            if active:
                builds.append({"digest": digest, "instances": sum(grove.values()),
                               "build_ms": float(fields["total_ms"]),
                               "ground_mesh_ms": float(fields["collision_ms"]),
                               "sample_ms": float(fields["sample_ms"])})
            grove = {}
        elif active and event == "GENESIS_NOTICE":
            end = datetime.strptime(stamp, "%Y.%m.%d-%H.%M.%S:%f")
            if end < start:
                raise ValueError("Log clock moved backwards")
            rows.append({"action": active, "notice_ms": round((end-start).total_seconds()*1000),
                         "builds": builds})
            builds = []
            active = None
    if not passed or expected != 8 or active or len(rows) != len(steps):
        raise ValueError("Incomplete WaymarkTest route or missing PASS")
    return {"visits": rows, "warnings": warnings}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    try:
        with args.log.open(encoding="utf-8-sig", errors="replace") as stream:
            print(json.dumps(visits(stream), indent=2, allow_nan=False))
    except (OSError, ValueError, KeyError, IndexError) as exc:
        parser.error(str(exc))
