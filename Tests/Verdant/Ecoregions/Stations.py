"""Summarize the frozen V15 traverse export without changing its sample set."""
import csv
import math
import sys
from itertools import groupby
from pathlib import Path


FAMILIES = ("OldGrowth Hardwood Mixed Young Mossy Meadow Clearing Riparian Marsh Mountain "
            "Subalpine Alpine Dune RockyCoast CoastalWood Storm").split()
VISITS = ["Bank", "Interior", "Renewal", "Opening", "Upland"]
NAMES = {"845b1ddb": "Wildwood", "996ef6ce": "Corrie", "cdc194a5": "Ridge"}


def xy(row):
    return int(row["X"]), int(row["Y"])


def heading(a, b):
    x, y = xy(a)
    u, v = xy(b)
    return {(4, 0): "E", (-4, 0): "W", (0, 4): "N", (0, -4): "S"}[u-x, v-y]


def read(path):
    with path.open(newline="", encoding="utf-8-sig") as data:
        routes = {}
        for key, items in groupby(csv.DictReader(data), lambda r: (r["Digest"], r["Survey"])):
            assert key not in routes
            rows = list(items)
            assert [r["Station"] for r in rows if r["Station"]] == VISITS
            assert rows[0]["Station"] == VISITS[0] and rows[-1]["Station"] == VISITS[-1]
            assert len({r["Snapshot"] for r in rows}) == 1
            assert len({xy(r) for r in rows}) == len(rows)
            for i, r in enumerate(rows):
                assert int(r["Index"]) == i and r["ProjectedCover"] == ""
                assert 0 <= float(r["OpticalShade"]) <= 1 and 0 <= float(r["Grade"]) <= .8
                assert math.isfinite(float(r["GroundM"]))
                assert xy(r)[1] >= -40 if key[1] == "0" else xy(r)[1] <= -56
                if r["Station"] and i:
                    assert i >= 2 and r["Lead"] == rows[i-1]["Lead"] == rows[i-2]["Lead"]
            routes[key] = rows
        return routes


def report(routes):
    for (digest, survey), rows in routes.items():
        name = NAMES[digest]
        moves = "".join(heading(a, b) for a, b in zip(rows, rows[1:]))
        print(name, survey, rows[0]["Snapshot"], len(moves)*4, "m", "peak grade",
              max(float(r["Grade"]) for r in rows))
        print("path", xy(rows[0]), moves)
        for i, row in enumerate(rows):
            if row["Station"]:
                print(i, row["Station"], xy(row), row["GroundM"],
                      moves[i] if i < len(moves) else "-",
                      heading(row, rows[i-1]) if i else "-",
                      FAMILIES[int(row["Lead"])], row["Weight"],
                      FAMILIES[int(row["Second"])], row["SecondWeight"],
                      row["Age"], row["Disturbance"], row["OpticalShade"])
        for label in ("Mossy", "Clearing", "Storm", "Riparian", "Marsh"):
            peak = max(rows, key=lambda r: float(r[label]))
            print(label, peak["Index"], peak[label], end=" ")
        print()
    print("unconnected", sorted({(k, s) for k in NAMES for s in ("0", "1")} - routes.keys()))


def directions(routes, path):
    """Yaw points at the next waypoint in each direction (+X to +Y)."""
    def yaw(a, b):
        return {"E": 0, "N": 90, "W": 180, "S": -90}[heading(a, b)]

    with path.open("x", newline="", encoding="ascii") as stream:
        fields = list(next(iter(routes.values()))[0]) + ["ForwardYawDeg", "ReverseYawDeg"]
        writer = csv.DictWriter(stream, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        for rows in routes.values():
            for i, row in enumerate(rows):
                writer.writerow(dict(row,
                    ForwardYawDeg=yaw(row, rows[i+1]) if i+1 < len(rows) else "",
                    ReverseYawDeg=yaw(row, rows[i-1]) if i else ""))


if __name__ == "__main__":
    result = read(Path(sys.argv[1]))
    if len(sys.argv) == 3:
        directions(result, Path(sys.argv[2]))
    report(result)
