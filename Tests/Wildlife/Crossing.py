"""Read a Core -WildTravel -WildsAudit editor log. No launch or player input.

Pass --flight to require an actual sensed approach and response in the same
trip as the tree change. Use --escape separately to measure an alarm-started
drop and run, including single-tree escapes, against the initial sensed pawn.
The path verifies motion, not camera visibility or continued pawn distance.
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


def measured_escape(path, strides, origin, axis):
    """Projection bounds separation gained from the pawn at alarm time."""
    if abs(math.hypot(*axis)-1.) > .0001 or not strides or strides[0][0] != 1:
        return None
    prior, drop, run = None, False, False
    peak = 0.
    for phase, clock, duration, a, b, _ in strides:
        if phase == 3:
            break
        if duration <= 0 or (prior is not None and (phase != 2 or math.dist(prior, a) > .01)):
            raise ValueError("Discontinuous escape")
        prior = b
        for now, point, effort in path:
            u = (now-float(clock))/duration
            if not .10 < u < .90:
                continue
            t = u*u*(3.-2.*u)
            xy = tuple(x+(y-x)*t for x, y in zip(a[:2], b[:2]))
            if math.dist(xy, point[:2]) > 1.3 or abs(effort-4*u*(1-u)) > .03:
                raise ValueError("Escape pose diverges from authority")
            drop |= phase == 1
            run |= phase == 2
            gain = sum((x-y)*d for x, y, d in zip(point, origin, axis))
            if phase == 2:
                peak = max(peak, gain)
    if drop and run and peak >= 150.:
        return peak


def crossings(stream, key=None, escape=False):
    # One site key can occur in different destinations. Never complete a
    # partial approach using the next island's clock, member or support.
    trips, starts, legs = [], {}, defaultdict(list)
    samples, calls, climbs = defaultdict(list), set(), {}
    alarms, departures = {}, []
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
                if escape:
                    xyz = re.search(r"animal_cm=([-\d.,]+)", line)[1]
                    alarms[visit, site, f["clock"]] = tuple(map(float, xyz.split(",")))
        elif "WILDS_CLIMB" in line:
            climbs[visit, site, f["clock"]] = float(re.search(r" to=[^,]+,([\d.]+)", line)[1])
        elif "source" in f:
            starts[site] = int(f["source"]), int(f["target"])
            legs[site] = []
            if escape and f.get("escape") == "1" and (visit, site, f["t"]) in alarms:
                axis = tuple(map(float, re.search(r"away=([-\d.,]+)", line)[1].split(",")))
                departures.append((visit, site, f["t"], axis, legs[site]))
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
    if escape:
        for visit, site, clock, axis, strides in departures:
            gain = measured_escape(samples[visit, member(site)], strides, alarms[visit, site, clock], axis)
            if gain is not None:
                yield visit, site, clock, gain
        return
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
    parser.add_argument("--escape", action="store_true", help="Require a sensed trunk escape and 150 cm gain")
    args = parser.parse_args()
    if args.escape and (args.flight or args.rise):
        parser.error("Run --escape separately from tree transfer checks")
    with args.log.open(encoding="utf8", errors="replace") as src:
        results = list(crossings(src, args.key, args.escape))
    if args.escape:
        if not results:
            raise SystemExit("No sampled alarm-started trunk escape with 150 cm gain")
        for v, k, t, gain in results:
            print(f"visit={v} key={k} sensed={t} projected_gain_cm={gain:.1f}")
        raise SystemExit(0)
    matches = 0
    for v, k, t, bounds, fled, high in results:
        if (args.flight and not fled) or (args.rise and not 94 <= high <= 106):
            continue
        print(f"visit={v} key={k} member={member(k)} arrived={t} bounds={bounds} flight={fled} grip_cm={high}")
        matches += 1
    if not matches:
        raise SystemExit("No fully sampled qualifying tree change")
