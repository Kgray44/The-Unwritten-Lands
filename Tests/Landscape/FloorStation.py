"""Compare one survey from Stations.csv: control forward, relief forward, control reverse,
relief reverse. Use each actual walk's log segment, with -WoodlandFloorWitness
and -WoodlandRefuges. Reached stations only. Screen visibility, motion and
continuous footing are independent V15 checks by the driver and reviewer.
"""
import csv
import math
from pathlib import Path
import sys

GROUPS = ("frond", "blade", "flower", "rush", "other")
NAMES = ("Bank", "Interior", "Renewal", "Opening", "Upland")


def direction(angle):
    return (angle+180.) % 360.-180.


def surveyed(log, backward, signature, table):
    digest, parents, area = signature
    rows = [r for r in table if (r["Digest"],r["Snapshot"],int(r["Survey"])) == signature]
    stations = [r for r in rows if r["Station"]]
    if ([r["Station"] for r in stations] != list(NAMES) or
            [int(r["Index"]) for r in rows] != list(range(len(rows)))):
        raise ValueError("No complete survey for this stand")
    sequence = ["V15_BEGIN", "V15_READY"] + ["V15_VALE", "V15_STOP"]*5 + ["V15_END"]
    if [kind for kind,_ in log] != sequence:
        raise ValueError("Missing or repeated V15 visit. Separate the actual walk segments.")
    begin, ready, end = log[0][1], log[1][1], log[-1][1]
    for kind, row in log:
        if kind not in ("V15_VALE","V15_READY"):
            if (row["digest"],int(row["survey"]),int(row["reverse"])) != (digest,area,int(backward)):
                raise ValueError("Changed stand, route or direction")
    count = 16*(len(rows)-1)+1
    if (begin["parents"] != parents or int(begin["metres"]) != 4*(len(rows)-1) or
            int(ready["probes"]) != count or int(end["probe"]) != count or
            end["result"] != "complete" or int(end["visits"]) != 5):
        raise ValueError("Incomplete grounded driver result")
    views = []
    yaw0 = None
    for i in range(5):
        j = 4-i if backward else i
        rest, foot = log[2+i*2][1],log[3+i*2][1]
        station = stations[j]
        if (int(foot["vertex"]) != int(station["Index"]) or foot["vale"] != "1" or
                int(foot["stop"]) != j or int(rest["stop"]) != j):
            raise ValueError("Wrong station or unavailable Vale witness")
        x,y,z,yaw = (float(foot[n]) for n in ("x","y","feet","yaw"))
        if (not all(map(math.isfinite, (x,y,z,yaw))) or
                math.hypot(x-int(station["X"]),y-int(station["Y"]))>.301 or
                abs(z-float(station["GroundM"]))>.351):
            raise ValueError("Stop outside its footprint")
        # AIsland can be yawed. Test relative bearings. The last stop
        # retains the incoming direction, as it has no next waypoint.
        field = "ReverseYawDeg" if backward else "ForwardYawDeg"
        heading = station[field]
        if not heading:
            heading = rows[int(station["Index"])+(1 if backward else -1)][field]
        delta = direction(yaw-float(heading))
        if yaw0 is None:
            yaw0 = delta
        if abs(direction(delta-yaw0))>.5:
            raise ValueError("Controller bearing changed from the frozen route")
        views.append((x,y,z,yaw))
    return views


def read(lines, trial, backward, table):
    log = []
    visits = []
    stamps = {}
    signature = None
    for line in lines:
        for event in ("V15_BEGIN","V15_READY","V15_STOP","V15_END","V15_VALE"):
            if event+" " in line:
                log.append((event,dict(item.split("=",1) for item in line.split(event+" ",1)[1].split() if "=" in item)))
                break
        for token, keys in (
            ("WOODLAND_PRIOR", ("digest", "canopy", "count", "stamp")),
            ("WILDWOOD_REGROWTH", ("proposed", "added", "ids")),
            ("WILDWOOD_FLOOR", ("roots", "outside", "trunks", "lupines", "faces", "patches")),
            ("WOODLAND_RELIEF", ("reads", "missing", "lower", "lift", "seat_kept")),
            ("V15_VALE", ()),
        ):
            if token+" " not in line:
                continue
            data = dict(pair.split("=", 1) for pair in line.split(token+" ", 1)[1].split() if "=" in pair)
            if keys:
                if token == "WOODLAND_RELIEF":
                    if not trial or int(data["missing"]) or int(data["reads"]) <= 0:
                        raise ValueError("Unexpected mode or missing canopy reads")
                one = tuple(data[k] for k in keys)
                if token == "WOODLAND_RELIEF":
                    one += (data.get("regional","0"),)
                if stamps.setdefault(token, one) != one:
                    raise ValueError("Changed stand "+token)
                continue
            sig = data["digest"], data["parents"], int(data["area"])
            if signature is None:
                signature = sig
            if signature != sig or sig[2] not in (0, 1):
                raise ValueError("A different population or survey entered the sample")
            counts, heights = [], []
            for group in GROUPS:
                n, h = map(int, data[group].split(","))
                if n < 0 or h < 0 or (n == 0) != (h == 0):
                    raise ValueError("Invalid height")
                counts.append(n)
                heights.append(h)
            if sum(counts) != int(data["count"]):
                raise ValueError("Missing roots")
            visits.append((int(data["stop"]), data["anchor"], counts, heights))
    if backward:
        visits.reverse()
    if [v[0] for v in visits] != list(range(5)):
        raise ValueError("Require five reached stations in direction of travel")
    if stamps["WOODLAND_PRIOR"][:2] != signature[:2]:
        raise ValueError("Different prior")
    if not stamps.get("WILDWOOD_REGROWTH") or not stamps.get("WILDWOOD_FLOOR"):
        raise ValueError("Missing foliage completion")
    if trial != ("WOODLAND_RELIEF" in stamps):
        raise ValueError("Missing candidate or control")
    return (signature, stamps, visits), surveyed(log, backward, signature, table)


def compare(runs):
    runs, views = zip(*runs)
    for left, right in ((0,1),(2,3)):
        for a,b in zip(views[left],views[right],strict=True):
            if math.dist(a[:3],b[:3])>.30 or abs(direction(a[3]-b[3]))>.5:
                raise ValueError("Driver feet or bearing differ in the same direction")
    if runs[:2] != runs[2:]:
        raise ValueError("Forward and reverse displays differ")
    (world, before, control), (test, after, active) = runs[:2]
    if world != test or before != {k:v for k, v in after.items() if k != "WOODLAND_RELIEF"}:
        raise ValueError("Different survey, grant, floor or canopy")
    print("Survey", world, "mean rest top along the plant axis (cm), n=0 kept")
    changed = 0
    for (station, key, counts, original), other in zip(control, active, strict=True):
        if other[:3] != (station, key, counts):
            raise ValueError("Anchor mismatch at "+NAMES[station])
        row = [NAMES[station]]
        for kind, n, a, b in zip(GROUPS, counts, original, other[3], strict=True):
            if n == 0:
                row.append(kind+" empty")
                continue
            if (kind in ("frond","rush") and b < a or kind in ("blade","flower") and b > a
                    or kind == "other" and a != b):
                raise ValueError("Unexpected silhouette change at "+NAMES[station])
            changed += int(a != b)
            row.append(f"{kind} {n}x {a/(100*n):.2f}->{b/(100*n):.2f}")
        print(" | ".join(row))
    print("Changed groups", changed, "of 25. This does not establish visibility or traversal.")


if __name__ == "__main__":
    if len(sys.argv) != 6:
        raise SystemExit("Provide V5 Stations.csv followed by control, trial, reverse control, reverse trial logs")
    with Path(sys.argv[1]).open(encoding="ascii",newline="") as table:
        survey = list(csv.DictReader(table))
    samples = []
    for i, path in enumerate(sys.argv[2:]):
        with Path(path).open(encoding="utf8", errors="replace") as stream:
            samples.append(read(stream, bool(i%2), i>=2, survey))
    compare(samples)
