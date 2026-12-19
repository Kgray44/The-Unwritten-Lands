"""Read a Core -WildTravel -WildsAudit editor log. No launch or player input.

Pass --flight to require an actual sensed approach and response in the same
trip as the tree change. The path verifies motion, not camera visibility.
"""
import argparse
from collections import defaultdict
import math
from pathlib import Path
import re


def member(key):
    def scramble(x):
        x = (x ^ (x >> 16)) * 0x7feb352d & 0xffffffff
        x = (x ^ (x >> 15)) * 0x846ca68b & 0xffffffff
        return x ^ (x >> 16)
    return scramble(key ^ scramble(1))


def vector(text, field):
    m = re.search(field + r"=X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)", text)
    if not m:
        raise ValueError(text)
    return tuple(map(float, m.groups()))


def crossings(stream, key=None):
    # One site key can occur in different destinations. Never complete a
    # partial approach using the next island's clock, member or support.
    trips, starts, legs = [], {}, defaultdict(list)
    samples, calls, climbs = defaultdict(list), set(), {}
    visit = 0
    closed = False
    for line in stream:
        if re.search(r"Fatal error|Ensure condition failed|Assertion failed|: Error:", line):
            raise ValueError(line.strip())
        if "LogExit: Exiting." in line or "Log file closed" in line:
            closed = True
        if "WILDS_SURVEY groups=" in line:
            starts.clear()
            legs.clear()
            visit += 1
        if "WILDS_PATH kind=6 " in line:
            p = re.search(r"id=(\d+) time=([\d.]+) xyz=([-\d.,]+) valid=(\d) effort=([\d.]+)", line)
            if not p or p[4] != "1":
                raise ValueError(line.strip())
            samples[visit, int(p[1])].append((float(p[2]), tuple(map(float, p[3].split(","))), float(p[5])))
            continue
        if not any(tag in line for tag in ("WILDS_CROSS ", "WILDS_ENCOUNTER key=", "WILDS_CLIMB key=")):
            continue
        f = dict(re.findall(r"(\w+)=([-\d.]+)", line))
        site = int(f["key"])
        if key is not None and site != key:
            continue
        if "WILDS_ENCOUNTER" in line:
            if f["sensed"] == "1" and f["cue"] in ("1", "2"):
                calls.add((visit, site, f["clock"]))
        elif "WILDS_CLIMB" in line:
            climbs[visit, site, f["clock"]] = float(re.search(r" to=[^,]+,([\d.]+)", line)[1])
        elif "source" in f:
            starts[site] = int(f["source"]), int(f["target"])
            legs[site] = []
        elif site in starts:
            if "phase" in f:
                legs[site].append((int(f["phase"]), f["t"], float(f["seconds"]),
                                   vector(line, "from"), vector(line, "to"), int(f["threat"])))
            elif "landed" in f:
                source, target = starts.pop(site)
                if f["changed"] == "1":
                    if source == target or int(f["landed"]) != target:
                        raise ValueError("Inconsistent support change")
                    trips.append((visit, site, f["t"], legs.pop(site), int(f["steps"])))
    if not closed:
        raise ValueError("Incomplete editor log")
    for visit, site, end, strides, count in trips:
        if not count or [v[0] for v in strides] != [1] + [2] * count + [3]:
            raise ValueError((site, "Incomplete drop, ground or regrip sequence"))
        flight, covered = False, set()
        path = samples[visit, member(site)]
        for i, (phase, clock, duration, a, b, alarm) in enumerate(strides):
            t = float(clock)
            next_t = float(strides[i+1][1] if i+1 < len(strides) else end)
            if duration <= 0 or t + duration > next_t + .002:
                raise ValueError((site, clock, "Truncated stride"))
            if i and math.dist(a, strides[i-1][4]) > .01:
                raise ValueError((site, clock, "Discontinuous takeoff"))
            sensed = (visit, site, clock) in calls
            if alarm and not sensed:
                raise ValueError((site, clock, "Unmatched alarm"))
            for now, point, effort in path:
                u = (now-t)/duration
                if not .10 < u < .90:
                    continue
                travel = u*u*(3-2*u)
                expected = tuple(x+(y-x)*travel for x, y in zip(a, b))
                # Timestamps and durations are logged to milliseconds.
                if math.dist(point[:2], expected[:2]) > 1.3 or abs(effort-4*u*(1-u)) > .03:
                    raise ValueError((site, clock, "Actual path diverges from authority"))
                heights = (14.,) if phase != 2 else (8.,) if alarm else (5.5, 8.)
                if min(abs(point[2]-expected[2]-4*u*(1-u)*h) for h in heights) > 1.3:
                    raise ValueError((site, clock, "Height discontinuity"))
                covered.add(i)
                flight |= bool(alarm and sensed)
        if len(covered) == len(strides):
            yield visit, site, end, count, flight, climbs.get((visit, site, end), 0.)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--key", type=int)
    parser.add_argument("--flight", action="store_true")
    parser.add_argument("--rise", action="store_true", help="Require the 94–106 cm follow-on climb")
    args = parser.parse_args()
    with args.log.open(encoding="utf8", errors="replace") as src:
        results = list(crossings(src, args.key))
    matches = 0
    for v, k, t, bounds, fled, high in results:
        if (args.flight and not fled) or (args.rise and not 94 <= high <= 106):
            continue
        print(f"visit={v} key={k} member={member(k)} arrived={t} bounds={bounds} flight={fled} grip_cm={high}")
        matches += 1
    if not matches:
        raise SystemExit("No fully sampled qualifying tree change")
