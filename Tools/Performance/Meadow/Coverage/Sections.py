"""B05 034 resident-key replay. Areas are potential missing XY ground coverage only."""
import argparse
from dataclasses import asdict, dataclass
from functools import lru_cache
from itertools import groupby
import json
from math import asin, ceil, cos, hypot, radians, sqrt, tan
from pathlib import Path


HEADER = "range step scan add retire variable paced tick center_x_cm look_dx tile_x tile_y".split()
FOV = (45, 65, 90, 110)
NEAR = 27.5


def frames(stream):
    """Validate a complete series and emit at most one resident set at a time."""
    if next(stream, "").rstrip("\r\n").split("\t") != HEADER:
        raise ValueError("Wrong resident header")
    previous = None
    seen = set()
    live = set()
    for line in stream:
        *case, tick, x, sign, i, j = map(int, line.rstrip("\r\n").split("\t"))
        radius, step, scan, add, retire, variable, paced = case
        if radius not in (2000, 4800, 6200) or step not in (72, 76) or paced not in (0, 1):
            raise ValueError("Wrong range, speed or scheduler")
        if variable not in (0, 1) or step != (76 if variable else 72) or min(scan, add, retire) <= 0:
            raise ValueError("Wrong cost profile")
        r = tick % 120
        if not 0 <= tick < 600 or x != step*min(r, 120-r) or sign != (1 if r < 60 else -1):
            raise ValueError("Wrong B05 pose")
        identity = tuple(case)
        if previous != (identity, tick):
            if previous is not None:
                yield *previous, live
            if previous is None or previous[0] != identity:
                if identity in seen or tick != 0 or (previous and previous[1] != 599):
                    raise ValueError("Repeated or incomplete trial")
                seen.add(identity)
            elif previous[1]+1 != tick:
                raise ValueError("Skipped tick")
            previous = (identity, tick)
            live = set()
        if (i, j) in live or len(live) >= 176:
            raise ValueError("Duplicate tile or resident overflow")
        live.add((i, j))
    if not previous or previous[1] != 599:
        raise ValueError("Incomplete last trial")
    yield *previous, live


def sector(a, b, c, d, radius, fov):
    """Area in one folded quadrant of [a,b] x [c,d] intersected by a view sector.

    Depth x is positive forward. The upper edge of the wedge meets the
    circular arc at radius*cos(half angle). Integrate each piece separately.
    """
    if c >= radius or b <= 0:
        return 0.
    angle = radians(fov*.5)
    slope = tan(angle)
    joint = radius*cos(angle)
    a = max(a, c/slope)
    b = min(b, sqrt(radius**2 - c**2))
    if b <= a:
        return 0.
    # First the rising line y = slope*x, then the circular upper edge.
    area = 0.
    if a < joint:
        high = min(joint, b)
        end = min(high, max(a, d/slope))
        area += (end-a)*(.5*slope*(end+a)-c) + (high-end)*(d-c)
    if b > joint:
        def integral(x):
            return .5*(x*sqrt(max(0., radius**2-x*x)) + radius**2*asin(x/radius))

        low = max(a, joint)
        start = min(b, max(low, sqrt(max(0., radius**2-d*d))))
        area += (start-low)*(d-c) + integral(b)-integral(start) - c*(b-start)
    return max(0., area)


@dataclass
class Exposure:
    ticks: int = 0
    nearest_m: float | None = None
    nearest_tick: int | None = None
    near_ticks: int = 0
    near_m2_s: float = 0.
    pre_fade_m2_s: float = 0.
    fade_m2_s: float = 0.
    max_m2: float = 0.
    outside_center_proxy_m2_s: float = 0.
    longest_ticks: int = 0
    ticks_without_center_alarm: int = 0


@lru_cache(maxsize=1024)
def sections(a_cm, c, radius, fov):
    a = a_cm*.01
    closest = hypot(max(a, c/tan(radians(fov*.5))), c)
    areas = tuple(sector(a, a+12, c, c+12, r, fov) for r in (NEAR, radius*.8, radius))
    return closest, areas


def measure(series):
    """Account for entire squares. A centre outside a wedge can still overlap it."""
    scores = {f: Exposure() for f in FOV}
    streak = {f: 0 for f in FOV}
    near_center = far_center = near_overlap = 0
    closest_all = float("inf")
    witness = None
    near_any_m2_s = 0.
    added = retired = 0
    prior = None
    for case, tick, live in series:
        radius = case[0]//100
        if radius < NEAR:
            raise ValueError("Use the 48 or 62 metre trial")
        if prior is not None:
            added += len(live-prior)
            retired += len(prior-live)
        prior = live
        r = tick % 120
        eye, sign = case[1]*min(r, 120-r), 1 if r < 60 else -1
        size = ceil(radius/12)+1
        cx = eye//1200
        per_fov = {f: [0., 0., 0., 0.] for f in FOV}
        near_gap = False
        centers_before = near_center + far_center
        for i in range(cx-size, cx+size+1):
            # Rotate into forward depth, then fold Y about the centre line.
            a = i*1200-eye if sign == 1 else eye-(i+1)*1200
            for j in range(-size, size):
                if (i, j) in live:
                    continue
                c = 12*min(abs(j), abs(j+1))
                nearest = hypot(max(0, a, -a-1200)*.01, c)
                if nearest >= radius:
                    continue
                center = hypot(a*.01+6, c+6)
                if nearest < closest_all:
                    closest_all = nearest
                    witness = dict(tick=tick, tile=[i,j], center_m=round(center, 3))
                if nearest < NEAR:
                    near_gap = True
                    x = a*.01
                    for start in (x, -x-12):
                        near_any_m2_s += .1*sector(start, start+12, c, c+12, NEAR, 180)
                near_center += center <= NEAR
                found = NEAR < center <= radius and a >= -600
                far_center += found
                if a <= -1200:
                    continue
                for fov in FOV:
                    closest, (near, full, total) = sections(a, c, radius, fov)
                    if total <= 1e-8:
                        continue
                    out = scores[fov]
                    if out.nearest_m is None or closest < out.nearest_m:
                        out.nearest_m, out.nearest_tick = closest, tick
                    totals = per_fov[fov]
                    totals[0] += near
                    totals[1] += full
                    totals[2] += total
                    if not found and center > NEAR:
                        totals[3] += total
        near_overlap += near_gap
        for fov, (near, full, total, outside) in per_fov.items():
            out = scores[fov]
            out.ticks += total > 0
            out.ticks_without_center_alarm += total > 0 and near_center + far_center == centers_before
            out.near_ticks += near > 1e-8
            out.near_m2_s += near*.1
            out.pre_fade_m2_s += full*.1
            out.fade_m2_s += (total-full)*.1
            out.outside_center_proxy_m2_s += outside*.1
            out.max_m2 = max(out.max_m2, total)
            streak[fov] = streak[fov]+1 if total else 0
            out.longest_ticks = max(out.longest_ticks, streak[fov])

    def rounded(value):
        return round(value, 3) if isinstance(value, float) else value

    return dict(inputs=case, additions=added, retirements=retired, near_center=near_center,
                far_center=far_center, near_overlap_ticks=near_overlap,
                near_any_m2_s=round(near_any_m2_s, 3), nearest_any_example=witness,
                nearest_any_m=round(closest_all, 3) if closest_all < radius else None,
                views={f: {k: rounded(v) for k, v in asdict(s).items()} for f, s in scores.items()})


def compare(path):
    if path.stat().st_size > 128 << 20:
        raise ValueError("Expected one bounded TSV")
    trials = {}
    with path.open(encoding="utf-8-sig") as stream:
        for case, series in groupby(frames(stream), key=lambda row: row[0]):
            if case[0] != 2000:
                trials[case] = measure(series)
    if not trials or any((*k[:-1], 1-k[-1]) not in trials for k in trials):
        raise ValueError("Missing paired scheduler")
    return list(trials.values())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tsv", type=Path)
    args = parser.parse_args()
    print(json.dumps(compare(args.tsv), indent=2, allow_nan=False))
