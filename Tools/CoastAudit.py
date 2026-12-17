"""Audit the Windward -ShoreWalk -GroveTest -CoastAudio and Companion PIE logs.

    python Tools/CoastAudit.py shore.log pair.log

Audio values are control levels sampled on footfalls. They cannot establish
audible playback, seamless loops, or temporal agreement with rendered motion.
"""

import argparse
import json
from pathlib import Path
import re


def check(condition, reason):
    if not condition:
        raise ValueError(reason)


def runtime(log, worlds):
    # Exclude authoring preview builds before the first game world.
    parts = re.split(r"LogWorld: Bringing World .*/UEDPIE_\d+_L_Windward\.", log)
    check(len(parts) == worlds + 1, "Unexpected Windward world count")
    digests = []
    for world in parts[1:]:
        builds = re.findall(r"GENESIS_ISLAND digest=([0-9a-fA-F]+)", world)
        check(len(builds) == 1, "Missing or repeated game-world build")
        digests.extend(builds)
    check(not re.search(r"GENESIS_(?:PIE|PAIR) FAIL|LogPython: Error:", log),
          "Failed PIE probe")
    return digests


def audit(shore, pair):
    digests = runtime(shore, 1) + runtime(pair, 2)
    digests.extend(re.findall(r"GENESIS_JOIN matched revision=\d+ digest=(\w+)", pair))
    check(len(digests) == 4 and len(set(digests)) == 1, "Island identity mismatch")
    check(shore.count("GENESIS_PIE PASS shore") == 1 and
          pair.count("GENESIS_PAIR PASS") == 1, "Missing or duplicate route result")
    check("GENESIS_CAMERA shore far" in shore and "GENESIS_CAMERA shore near" in shore,
          "Missing shore camera result")
    tree = next((name for name in ("SM_FirNanite", "SM_FirRange", "SM_Fir") if f"GENESIS_GROVE {name} " in shore), "SM_Spruce")
    stone = "SM_BoulderFit" if "GENESIS_GROVE SM_BoulderFit " in shore else "SM_Boulder"
    for mesh in (tree, stone):
        check(f"GENESIS_OBSTACLE {mesh} hit=1 item=0" in shore, f"Missing {mesh} probe hit")
    warnings = pair.count("FNetGUIDCache::SupportsObject:")
    check(not warnings, f"{warnings} unsupported network object warnings")
    check("terrain=IslandGround" in pair, "Missing stable shared movement base")
    movement = re.search(r"GENESIS_PAIR server_cm=([\d.]+) discrepancy_cm=([\d.]+) "
                         r"host_gap_cm=([\d.]+) peer_gap_cm=([\d.]+)", pair)
    check(movement, "Missing paired movement and camera telemetry")
    distance, error, host, peer = map(float, movement.groups())
    check(distance > 350 and error < 15 and host > 200 and peer < 120,
          "Unexpected movement or camera separation")

    levels = []
    for line in shore.splitlines():
        if "GENESIS_AUDIO " not in line:
            continue
        fields = dict(token.split("=", 1) for token in line.split("GENESIS_AUDIO ")[1].split())
        check(int(fields["foot"]) == len(levels) + 1, "Discontinuous footfall sequence")
        check(fields["loops"] == "1", "Missing ambient loop at footfall")
        sample = tuple(float(fields[key]) for key in ("gust", "wind", "surf"))
        check(all(0 <= x <= 1 for x in sample), "Invalid audio level")
        levels.append(sample)
    check(len(levels) >= 2, "Too few audio samples")
    gust, wind, surf = zip(*levels)
    check(max(gust) > min(gust) and max(wind) > min(wind), "Flat gust or wind response")
    check(surf[-1] > surf[0], "No surf rise toward shore")
    return {"digest": digests[0], "footfalls": len(levels),
            "gust_range": [min(gust), max(gust)], "wind_range": [min(wind), max(wind)],
            "surf_first_last": [surf[0], surf[-1]],
            "application_mute_logged": "muted by the application volume" in shore,
            "net_object_warnings": warnings, "server_cm": distance, "discrepancy_cm": error,
            "host_gap_cm": host, "peer_gap_cm": peer}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("shore", type=Path)
    cli.add_argument("pair", type=Path)
    args = cli.parse_args()
    try:
        report = audit(*(p.read_text(encoding="utf-8-sig", errors="replace")
                         for p in (args.shore, args.pair)))
        print(json.dumps(report, indent=2, allow_nan=False))
    except (OSError, ValueError, KeyError) as exc:
        cli.error(str(exc))
