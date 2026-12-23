"""Summarize a ForestGround.cpp capture with the Python standard library.

The 4 m triangle centroid represents 8 horizontal m². All areas are
quadrature estimates, never continuous footprint or planting approvals.
Scatter rows are the actual jittered cells, counted separately.
"""
from collections import Counter, defaultdict, namedtuple
from csv import DictReader
from pathlib import Path
from statistics import median
from struct import Struct, pack, unpack
import sys

Row = namedtuple("Row", """
    i j half x y z grade moisture soil bedrock exposure sediment talus curvature
    area coast channel woods meadow distance edge dry site clear spruce birch maple
    odds rival form nx ny
""")
RECORD = Struct("<32f")
WORLDS = ("Wildwood", "Ridge", "Corrie")


def in_bounds(x, y):
    return 0 <= x < 144 and abs(y) < 48


def near(p):
    return in_bounds(p.x, p.y)


def zones(world, p):
    # Ecological survey strata only. Preserve the actual form's envelope.
    if p.coast < 9 or p.z < 4.8 or p.bedrock >= .24:
        return
    z, s, m, e, t = p.z, p.soil, p.moisture, p.exposure, p.sediment
    if world == "Wildwood":
        if p.maple and z < 44 and s >= .70 and .39 <= m <= .74 and e < .30:
            yield "hollow"
        if p.birch and z < 40 and s >= .66 and .22 <= m < .39 and e < .30:
            yield "fringe"
    elif world == "Ridge":
        if p.birch and s >= .70 and t >= .08 and e < .42 and .30 <= m < .72:
            yield "bench"
        if p.spruce and z >= 11 and s >= .64 and t < .08 and .20 <= e <= .48 and .22 <= m <= .54:
            yield "spur"
    else:
        if p.birch and z < 23 and s >= .72 and .30 <= m < .72 and e < .31:
            yield "valley"
        if p.spruce and 23 <= z < 70 and s >= .64 and .26 <= m < .67 and e < .46:
            yield "lee"
        if p.spruce and z >= 70 and s >= .62 and m >= .32 and e < .48:
            yield "upper"


def largest(faces):
    # Join across an edge of the real split, never across a single corner.
    left = {(p.i, p.j, p.half): p for p in faces}
    best = []
    while left:
        component = [left.popitem()[1]]
        for p in component:
            i, j, h = p.i, p.j, p.half
            d = 2*h - 1
            for key in ((i, j, 1-h), (i+d, j, 1-h), (i, j+d, 1-h)):
                if key in left:
                    component.append(left.pop(key))
        if len(component) > len(best):
            best = component
    if not best:
        return "none"
    def bounds(a):
        return (round(min(a), 1), round(max(a), 1))
    return (len(best)*8, bounds([p.x for p in best]), bounds([p.y for p in best]),
            "median Woods %.3f" % median(p.woods for p in best))


def survey(file, world):
    counts, gaps, sites = Counter(), [], []
    trees = {}
    while True:
        raw = file.read(RECORD.size)
        if len(raw) != RECORD.size:
            raise ValueError("Incomplete " + world)
        p = Row(*RECORD.unpack(raw))
        if p.half == -2:
            break
        fit = p.spruce or p.birch
        if p.half == -1:
            if p.form:
                trees[(p.x, p.y)] = p
            if fit and p.distance >= 8:
                counts["bare cells"] += 1
                counts["fail odds"] += not p.odds
                counts["fail odds only before form"] += not p.odds and not p.rival
            if fit and p.edge > 0:
                counts.update(zones(world, p))
            continue
        if p.half not in (0, 1):
            raise ValueError("Invalid face")
        if p.dry:
            counts["dry"] += 1
            counts["steep"] += p.grade > (.97**-2-1)**.5
            if p.distance >= 8 and p.soil >= .60 and p.bedrock <= .35 and .25 <= p.grade < .45:
                counts["soil slopes m2"] += 8
        counts["site"] += int(p.site)
        counts["clear"] += int(p.clear)
        if fit:
            counts["fit"] += 1
            if p.distance >= 8:
                gaps.append(p)
            if p.edge > 0 and near(p):
                sites.append(p)
    print(world, "trees", len(trees), "near", sum(map(near, trees.values())), dict(counts))
    print("  rootable, >=8 m from stem, m2", len(gaps)*8, "largest", largest(gaps))
    print("  near outside crown bounds, m2", len(sites)*8, "largest", largest(sites))
    return trees, counts["fit"], gaps, sites


def residuals(world, original, gaps, sites, path):
    # Optional Biosphere stand proposal. Require the whole same control
    # projected XY and form set. Count only coverage of previously open faces.
    bucket, seen, old, positions = defaultdict(list), set(), {}, {}
    slope_count = dry_count = 0
    with path.open(encoding="utf-8-sig", newline="") as source:
        for row in DictReader(source):
            x, y, radius = (float(row[k]) for k in ("X", "Y", "Crown"))
            key = unpack("<ff", pack("<ff", x, y))
            form, identity = int(row["Form"]), int(row["Id"])
            if not (abs(x) <= 512 and abs(y) <= 512 and 0 < radius <= 8):
                raise ValueError("Unexpected position or crown")
            if key in positions or identity in seen:
                raise ValueError("Duplicate position or identity")
            if int(row["Original"]):
                old[key] = form
            if int(row["Slope"]):
                slope_count += 1
                dry_count += float(row["Moisture"]) < .38
            bucket[x//8, y//8].append((x, y, radius))
            seen.add(identity)
            positions[key] = form
    if old != {xy: p.form for xy, p in original.items()}:
        raise ValueError("Control positions or forms differ in " + world)

    def open_face(p, crown):
        i, j = p.x//8, p.y//8
        for u in (i-1, i, i+1):
            for v in (j-1, j, j+1):
                for x, y, r in bucket.get((u, v), ()):
                    limit = r if crown else 8
                    if (x-p.x)**2 + (y-p.y)**2 < limit**2:
                        return False
        return True

    remaining = [p for p in sites if open_face(p, True)]
    print(path.name, "remaining distant m2", 8*sum(open_face(p, False) for p in gaps),
          "near open m2", 8*len(remaining), "largest", largest(remaining))
    print("  total", len(positions), "near", sum(in_bounds(*xy) for xy in positions),
          "101", sum(code == 101 for code in positions.values()),
          "slope rows", slope_count, "of those below .38 moisture", dry_count)
    return positions


def main(path, *proposals):
    if len(proposals) % 3:
        raise ValueError("Pass CSV triples in Wildwood, Ridge, Corrie order")
    with Path(path).open("rb") as file:
        results = [survey(file, name) for name in WORLDS]
        if file.read(1):
            raise ValueError("Trailing data")
    # This receipt is for Windows 128's controls only. The C++ probe already
    # checks the full ordered tree and terrain identities before writing.
    assert [(len(t), fit, len(bare)) for t, fit, bare, _ in results] == [
        (1608, 6342, 745), (1446, 5959, 926), (1008, 5357, 1225)]
    a, b = results[0][0], results[1][0]
    shared = a.keys() & b.keys()
    same = {xy for xy in shared if a[xy].form == b[xy].form}
    overlap = len(shared), len(same), sum(near(a[k]) for k in shared), sum(near(a[k]) for k in same)
    assert overlap == (1041, 1012, 38, 37)
    print("Wildwood vs Ridge, same XY and same form, island then near", overlap)

    for first in range(0, len(proposals), 3):
        a, b, _ = [residuals(world, t, gaps, sites, Path(proposals[first+i]))
                   for i, (world, (t, _, gaps, sites)) in enumerate(zip(WORLDS, results))]
        shared = a.keys() & b.keys()
        same = {xy for xy in shared if a[xy] == b[xy]}
        print("Wildwood vs Ridge, same XY and same form, island then near",
              len(shared), len(same), sum(in_bounds(*p) for p in shared), sum(in_bounds(*p) for p in same))


if __name__ == "__main__":
    main(*sys.argv[1:])
