"""Neighbour and stand sampling from BeltStudy CSVs. No renderer or asset load.

Use only trees with physical trunks. The padded radii include sway and are
upper limits on reach. The smaller radii are sensitivity tests, not meshes.
"""
from collections import defaultdict
import csv
from math import cos, sin, floor, hypot, sqrt, tau
from pathlib import Path
from statistics import mean, median
import sys


def read(folder, name):
    with (folder/(name+".csv")).open(encoding="ascii", newline="") as stream:
        return {int(p["Id"]): (float(p["X"]), float(p["Y"]), float(p["Crown"]), int(p["Form"]))
                for p in csv.DictReader(stream) if p["Body"] == "1"}


def study(base, current):
    assert base.items() <= current.items()
    cells = defaultdict(list)
    for key, (x, y, crown, form) in current.items():
        cells[floor(x/12), floor(y/12)].append((key, x, y, crown, form))
    nearest, count, touch, core, inner = [], [], [], [], []
    linked, surround = 0, 0
    # Forty-eight fixed, equal-area samples between 2 and 8 m of each
    # original trunk. Results weight original trees equally, not land area.
    disk = [(sqrt(4+60*(k+.5)/48)*cos(k*tau*.38196601125),
             sqrt(4+60*(k+.5)/48)*sin(k*tau*.38196601125)) for k in range(48)]
    for key, (x, y, r, _) in base.items():
        i, j = floor(x/12), floor(y/12)
        closest = 12.
        n = full = modest = small = 0
        prev = []
        for u in range(i-2, i+3):
            for v in range(j-2, j+3):
                for other, a, b, s, _ in cells.get((u, v), ()):
                    dx, dy = a-x, b-y
                    if other == key or abs(dx)>13. or abs(dy)>13.:
                        continue
                    d = hypot(dx, dy)
                    closest = min(closest, d)
                    n += d <= 8.
                    full += d <= r+s
                    modest += d <= .75*(r+s)
                    small += d <= .60*(r+s)
                    if d < 8.+.75*s:
                        prev.append((dx, dy, (.75*s)**2))
        nearest.append(closest)
        count.append(n)
        touch.append(full)
        core.append(modest)
        inner.append(small)
        for xx, yy in disk:
            hits = 0
            for dx, dy, rr in prev:
                if (xx-dx)*(xx-dx)+(yy-dy)*(yy-dy) <= rr:
                    hits += 1
            linked += hits >= 1
            surround += hits >= 2
    scale = 100./len(base)
    return {
        "trees": len(current),
        "old": len(base),
        "median_nearest_m_12m_cap": median(nearest),
        "mean_neighbours_8m": mean(count),
        "at_least_four_pct": sum(n>=4 for n in count)*scale,
        "overlap_100_pct": sum(n>0 for n in touch)*scale,
        "overlap_75_pct": sum(n>0 for n in core)*scale,
        "overlap_60_pct": sum(n>0 for n in inner)*scale,
        "overlap_75_three_plus_pct": sum(n>=3 for n in core)*scale,
        "annulus_covered_75_pct": linked*scale/len(disk),
        "annulus_double_75_pct": surround*scale/len(disk),
    }


if __name__ == "__main__":
    folder = Path(sys.argv[1])
    for island in ("Wildwood", "Corrie", "Ridge"):
        original = read(folder, island+"Original")
        old = study(original, original)
        for tag in ("Original", "Belt", "Slope"):
            stats = old if tag=="Original" else study(original, read(folder, island+tag))
            assert stats["overlap_60_pct"] <= stats["overlap_75_pct"] <= stats["overlap_100_pct"]
            assert stats["annulus_covered_75_pct"] >= old["annulus_covered_75_pct"]
            print(island, tag, " ".join(f"{k}={v:.2f}" for k,v in stats.items()))
