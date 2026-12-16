"""Read a WaymarkTest PIE log or inspect builds in another Unreal log.

    python Tools/VisitTiming.py Saved/Logs/UnwrittenLands.log
    python Tools/VisitTiming.py --builds Saved/Logs/UnwrittenLands.log

Wall time spans a scripted action through the corresponding HUD notice. Earlier
includes the B input dispatch. A build's total excludes teardown and teleport.
Batch registration includes instance submission and any GroveTest trace.
Counts describe generated instances. Legacy logs have null batch timings.
"""

import argparse
from datetime import datetime
import json
import math
from pathlib import Path
import re


def milliseconds(value):
    ms = float(value)
    if not math.isfinite(ms) or ms < 0:
        raise ValueError("Invalid duration")
    return ms


def events(lines):
    """Group grove lines with their enclosing build, including editor previews."""
    batches = []
    probe = None
    for line in lines:
        match = re.match(r"^\[([\d.:-]+)\].*?(WAYMARK_STEP|GENESIS_\w+) (.*)", line)
        if not match:
            continue
        stamp, event, body = match.groups()
        if event not in {"GENESIS_GROVE", "GENESIS_OBSTACLE", "GENESIS_ISLAND"}:
            yield stamp, event, body
            continue
        fields = dict(item.split("=", 1) for item in body.split() if "=" in item)
        if event == "GENESIS_OBSTACLE":
            probe = (body.split()[0], int(fields["hit"]), int(fields["item"]))
        elif event == "GENESIS_GROVE":
            mesh = body.split()[0]
            count = int(fields["count"])
            if count < 0 or (probe and probe[0] != mesh):
                raise ValueError(f"Invalid grove record for {mesh}")
            batch = {"mesh": mesh, "count": count}
            for field in ("placement_ms", "register_ms"):
                batch[field] = milliseconds(fields[field]) if field in fields else None
            if probe:
                batch["probe"] = {"hit": probe[1], "item": probe[2]}
                probe = None
            batches.append(batch)
        else:
            if probe:
                raise ValueError("Missing grove record for obstacle probe")
            yield stamp, event, {
                "digest": fields["digest"], "vertices": int(fields["vertices"]),
                "instances": sum(b["count"] for b in batches), "batches": batches,
                "build_ms": milliseconds(fields["total_ms"]),
                "ground_mesh_ms": milliseconds(fields["collision_ms"]),
                "sample_ms": milliseconds(fields["sample_ms"]),
            }
            batches = []
    if batches or probe:
        raise ValueError("Incomplete island build")


def island_builds(lines):
    result = [{"stamp": stamp, **body} for stamp, event, body in events(lines)
              if event == "GENESIS_ISLAND"]
    if not result:
        raise ValueError("No island builds")
    return result


def visits(lines):
    steps = {2: "save", 3: "new", 4: "earlier", 6: "continue"}
    rows = []
    builds = []
    seen = {}
    warnings = []
    active = None
    expected = 0
    passed = False
    for stamp, event, body in events(lines):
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
        elif event == "GENESIS_ISLAND":
            digest = body["digest"]
            sizes = (body["vertices"], sorted((b["mesh"], b["count"]) for b in body["batches"]))
            if seen.setdefault(digest, sizes) != sizes:
                warnings.append(f"Vertex or grove counts changed for {digest}")
            if active:
                builds.append(body)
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
    parser.add_argument("--builds", action="store_true",
                        help="Show every build, including previews, without asserting route success")
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    try:
        with args.log.open(encoding="utf-8-sig", errors="replace") as stream:
            report = island_builds(stream) if args.builds else visits(stream)
            print(json.dumps(report, indent=2, allow_nan=False))
    except (OSError, ValueError, KeyError, IndexError) as exc:
        parser.error(str(exc))
