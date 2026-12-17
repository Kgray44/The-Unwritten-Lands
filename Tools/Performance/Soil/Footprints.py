"""Synthetic ground planes for 043. Run from the root with

    python -B -m Tools.Performance.Soil.Footprints [--json]
    python -B -m unittest Tools.Performance.Soil.TestFootprints

The Meadow/CoastMaterials chain converts world cm to metres. WildFloor
projects those metres before applying the four bands inherited by Loam.
Model full 2x2 fine derivatives and two possible contiguous wave layouts.
No terrain generation, material mask, occlusion, jitter, helper lanes,
compiler, timing or GPU prediction. Exclude sky, clipped and partial groups.
Tilt changes compare the same screen tiles, without world-space tracking.
"""
import argparse
from dataclasses import dataclass
import json
import math


@dataclass(frozen=True)
class Plane:
    name: str
    height: float  # vertical separation in metres at the camera's XY
    pitch: float  # UE degrees, positive up
    yaw: float
    fov: float = 75.0  # horizontal degrees, square pixels
    along: float = 0.0  # rise per metre along level camera heading
    across: float = 0.0  # rise per metre to camera right


# Island.cpp and Horizon.h supply Clearing and Shallows angles. Clearing
# height is synthetic. Shallows assumes a plane at sea level below the eye.
# CreekReview.py supplies -37 ford and -30 bank pitches. Its heading is
# relative to the creek, so assume a +X course. All slopes are synthetic.
VIEWS = (
    Plane("turf", 1.8, -8, 4),
    Plane("shallows", 1.5, -46, 12),
    Plane("beach", 1.5, -6, -23, 75, -.06, .02),
    Plane("wet-ford", 1.7, -37, -47, 90, -.18, .22),
    Plane("upstream", 1.7, -30, 155, 90, .20, -.32),
    Plane("bank-tilt-12", 1.7, -12, 155, 90, -.12, .32),
    Plane("bank-tilt-10", 1.7, -10, 155, 90, -.12, .32),
    Plane("bank-tilt-08", 1.7, -8, 155, 90, -.12, .32),
)
BANDS = tuple(.214 * 4.57**i for i in range(4))


def visible(value):
    """1 - smoothstep(.24,.84,value), factored to avoid rounding tiny positives away."""
    if value >= .84:
        return 0.
    if value <= .24:
        return 1.
    t = (value - .24) / (.84 - .24)
    return (1.-t)**2 * (1.+2.*t)


def kept(footprint):
    """Band bodies reached with a break before work on zero visibility, i >= 2."""
    for i in (2, 3):
        if visible(footprint * BANDS[i]) == 0.:
            return i
    return 4


def projector(view, width, height):
    """Ray-plane intersection at pixel centres. A constant world UV offset cancels."""
    if (width < 8 or height < 8 or width > 8192 or height > 8192 or width % 8 or height % 8
            or not 0 < view.fov < 180 or view.height <= 0
            or not all(math.isfinite(x) for x in (view.height, view.pitch, view.yaw,
                                                  view.along, view.across))):
        raise ValueError("Invalid camera or tile grid")
    pitch, yaw = map(math.radians, (view.pitch, view.yaw))
    cp, sp, cy, sy = math.cos(pitch), math.sin(pitch), math.cos(yaw), math.sin(yaw)
    scale = 2.*math.tan(math.radians(view.fov)*.5)/width

    def pixel(x, y):
        right = (x+.5-width*.5)*scale
        up = (height*.5-y-.5)*scale
        ahead = cp-up*sp
        dz = sp+up*cp
        denom = view.along*ahead + view.across*right - dz
        if denom <= 0.:
            return None
        t = view.height/denom
        distance = t*math.sqrt(1.+right*right+up*up)
        if not .1 <= distance <= 160.:
            return None
        return (t*(cy*ahead-sy*right+.14*dz), t*(sy*ahead+cy*right-.19*dz), distance)

    return pixel


def quad(a, b, c, d):
    """Lane order TL, TR, BL, BR. ddx is shared across a row, ddy down a column."""
    def length(p, q):
        return math.hypot(p[0]-q[0], p[1]-q[1])
    top, bottom, left, right = length(a, b), length(c, d), length(a, c), length(b, d)
    return max(top, left), max(top, right), max(bottom, left), max(bottom, right)


def tile(pixel, x, y):
    # Two 8x4 groups also form one 8x8 group. Keep all quads intact.
    samples = []
    for j in range(y, y+8, 2):
        for i in range(x, x+8, 2):
            points = (pixel(i, j), pixel(i+1, j), pixel(i, j+1), pixel(i+1, j+1))
            if None in points:
                samples.extend([None]*4)
            else:
                samples.extend((kept(f), p[2]) for f, p in zip(quad(*points), points))
    return samples


@dataclass
class Counts:
    complete: int = 0
    mixed: int = 0
    both_zero: int = 0
    last_zero: int = 0
    stock: int = 0
    lane_bands: int = 0
    group_bands: int = 0

    def add(self, bands):
        # An executing group may need a full band even for one active lane.
        high = max(bands)
        self.complete += 1
        self.mixed += min(bands) != high
        self.both_zero += high == 2
        self.last_zero += high < 4
        self.stock += 4*len(bands)
        self.lane_bands += sum(bands)
        self.group_bands += high*len(bands)
        return high

    def summary(self):
        def omitted(count):
            return round(100.*(self.stock-count)/self.stock, 3) if self.stock else None
        return dict(vars(self), lane_omitted_pct=omitted(self.lane_bands),
                    group_omitted_pct=omitted(self.group_bands))


def analyze(view, width, height, history=None):
    """Six stratified tile columns and all tile rows. Optional history tracks the last tilt."""
    pixel = projector(view, width, height)
    rows = {}
    columns = min(6, width//8)
    totals = {n: Counts() for n in (32, 64)}
    bins = {n: [Counts(), Counts(), Counts()] for n in totals}
    current = {}
    overlap = dict.fromkeys(totals, 0)
    changed = dict.fromkeys(totals, 0)
    for y in range(0, height, 8):
        for col in range(columns):
            x = int((col+.5)*(width//8)/columns)*8
            samples = tile(pixel, x, y)
            for n in totals:
                for start in range(0, 64, n):
                    group = samples[start:start+n]
                    if None in group:
                        continue
                    bands, ranges = zip(*group)
                    high = totals[n].add(bands)
                    if history is not None:
                        key = width, height, n, x, y, start
                        current[key] = high
                        if key in history:
                            overlap[n] += 1
                            changed[n] += history[key] != high
                    distance = sum(ranges)/n
                    bins[n][int(distance >= 8)+int(distance >= 24)].add(bands)
    if history is not None:
        history.clear()
        history.update(current)
    for n, total in totals.items():
        attempted = columns*(height//8)*(64//n)
        rows[n] = dict(total.summary(), excluded=attempted-total.complete,
                       overlap=overlap[n], changed=changed[n],
                       range_m={k: c.summary() for k, c in zip(("under8", "8to24", "24to160"), bins[n])})
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true", help="Include counts and mean group range bins")
    args = parser.parse_args()
    results = {}
    if not args.json:
        print("Synthetic planes, complete groups only. Percent of four band bodies omitted.")
        print("view            grid      lanes  complete excluded  mixed   lane%  group%  tilt changes/overlap")
    for width, height in ((2560, 1600), (1280, 800)):
        grid = f"{width}x{height}"
        results[grid] = {}
        history = {}
        for view in VIEWS:
            result = analyze(view, width, height, history if view.name.startswith("bank-tilt") else None)
            results[grid][view.name] = result
            if not args.json:
                for lanes, row in result.items():
                    movement = f"  {row['changed']}/{row['overlap']}" if row['overlap'] else ""
                    print(f"{view.name:15} {grid:10} {lanes:3} {row['complete']:8} {row['excluded']:8}"
                          f" {row['mixed']:6} {row['lane_omitted_pct']:7.3f} {row['group_omitted_pct']:7.3f}"
                          f"{movement}")
    if args.json:
        print(json.dumps(results, allow_nan=False))


if __name__ == "__main__":
    main()
