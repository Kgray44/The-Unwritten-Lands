"""Read a P16 diagnostic-cost trial. Keep this separate from ordinary B14."""
import argparse
import json
from pathlib import Path
import re

from ..Experience import WayfinderProfile as B14
from .FordReturn import require

STAMP = re.compile(r"perception=(\d) arm=([012]) first=(\d{1,19}) last=(\d{1,19}) "
                   r"checked=181 graph=181 scans=(0|181) labels=(0|181) faults=0 wall_us=([1-9]\d{0,10})")
LIMIT = 8 << 20


def report(text):
    require(len(text) <= LIMIT and "\x00" not in text, "log bounds")
    command, = re.findall("LogInit: Command Line: (.*)", text)
    tokens = [word.strip('"').lower() for word in command.split()]
    required = B14.REQUIRED | {"-wayfindermetercost", "-worldperceptioncost"}
    for flag in required:
        require([w for w in tokens if w.startswith(flag)] == [flag], "launch flags")
    require(not any(w.startswith(("-wayfindermeteraudit", "-benchmark", "-fps", "-deterministic",
                                  "-usefixedtimestep", "-perceptionaudit", "-freegaze", "-gazepreferences",
                                  "-gazerestart", "-fieldcamera", "-fieldevidence", "-turnsurvey"))
                    for w in tokens), "mixed controls")

    # Validate the additional marker between each transition and its summary.
    # Hand only the original, unmodified B14 events to its strict route parser.
    ordinary, receipts = [], []
    active = seen = False
    for line in text.splitlines():
        if "WAYFINDER perception=" in line:
            record = STAMP.fullmatch(line.partition("WAYFINDER ")[2].strip())
            i = len(receipts)
            require(active and not seen and i < 9 and record and line.count("WAYFINDER ") == 1
                    and not B14.BAD.search(line) and ": Warning:" not in line
                    and "GENESIS_" not in line and "LogInit:" not in line, "readout receipt")
            index, arm, first, last, scans, labels, wall = map(int, record.groups())
            require(index == i and arm == B14.CONDITIONS[i] and 0 < first == last-180
                    and (not i or first == receipts[-1]["first"]+225)
                    and scans == (181 if arm else 0) and labels == (181 if arm == 2 else 0), "sequence")
            receipts.append(dict(first=first, last=last, graph=181, scans=scans,
                                 text_submissions=labels, wall_us=wall))
            seen = True
            continue
        if "WAYFINDER transition=" in line:
            require(not active, "interrupted")
            active = True
        if "WAYFINDER profile=" in line:
            require(active and seen, "missing audit")
            active = seen = False
        ordinary.append(line)
    require(len(receipts) == 9 and not active, "incomplete")
    result = B14.profile(ordinary)
    for window, receipt in zip(result["windows"], receipts, strict=True):
        wall = receipt["wall_us"]
        require(180e6/(wall+.5)-.00501 <= window["engine_hz"] <= 180e6/(wall-.5)+.00501,
                "wall time")
        window["audit"] = receipt
    result.update(timing="wall", chart_submission="PASS", presentation="NOT RUN",
                  arms=dict(off="base graph only", hidden="graph and bounds scan",
                            chart="graph, bounds scan and readout text"))
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    with args.log.open("rb") as stream:
        raw = stream.read(LIMIT+1)
    require(len(raw) <= LIMIT, "oversized")
    print(json.dumps(report(raw.decode("utf-8-sig")), indent=2, allow_nan=False))
