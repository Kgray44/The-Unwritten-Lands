"""Validate one private native V15 log against the frozen journey. No game writes."""
import argparse
import csv
import math
import re
from pathlib import Path


def require(value, error):
    if not value:
        raise ValueError(error)


def field(line):
    return dict(re.findall(r"(\w+)=([^\s]+)", line))


def rows_for(stations, digest, survey):
    with stations.open(newline="", encoding="utf-8-sig") as data:
        rows = [r for r in csv.DictReader(data) if r["Digest"] == digest and r["Survey"] == survey]
    require(rows and len(rows) > 1, "missing signed survey")
    return rows


def inspect(lines, stations, sound=None, deposits=None, vale=False, views=False):
    """A begin, one completed traversal and no missing or shuffled edge targets."""
    events = [(m[1], field(line)) for line in lines if (m := re.search(r"\bV15_([A-Z]+) ", line))]
    def only(kind):
        hits = [r for k, r in events if k == kind]
        require(len(hits) == 1, f"expected one {kind}, found {len(hits)}")
        return hits[0]
    begin, end = only("BEGIN"), only("END")
    require(end["result"] == "complete" and end["visits"] == "5", f"native rejection {end}")
    require(not any(k in ("BLOCK", "SUPPORT") for k, _ in events), "blocked sweep")
    ready = only("READY")
    require(0 < float(ready["radius"]) <= 44.01 and float(ready["half"]) >= float(ready["radius"]),
            "invalid capsule")
    digest, survey, reverse = (begin[k] for k in ("digest", "survey", "reverse"))
    require(reverse in ("0", "1"), "direction")
    rows = rows_for(stations, digest, survey)
    n = len(rows)-1
    require(begin["parents"] == rows[0]["Snapshot"] and int(begin["metres"]) == n*4, "changed forest")
    require(int(ready["probes"]) == int(end["probe"]) == n*16+1, "incomplete probe pass")
    if reverse == "1":
        rows.reverse()
    markers = [("BEGIN", None), ("READY", None)]
    for i, row in enumerate(rows):
        if i < n:
            markers.append(("EDGE", rows[i+1]["Index"]))
        if row["Station"]:
            markers.append(("STOP", row["Index"]))
    # When entering an intermediate station the driver announces the next
    # edge before settling there. The final station has no outgoing edge.
    markers.append(("END", None))
    path = [(kind, r.get("to", r.get("vertex"))) for kind, r in events
            if kind in ("BEGIN", "READY", "EDGE", "STOP", "END")]
    require(path == markers, "missed, duplicate or unordered leg")
    stops = [r for k, r in events if k == "STOP"]
    for r in stops+[end]:
        require((r["digest"], r["survey"], r["reverse"]) == (digest, survey, reverse), "changed identity")
    if views:
        shots = [r for k, r in events if k == "VIEW"]
        require([s["stop"] for s in shots] == [s["stop"] for s in stops], "missing station view")
        for shot, stop in zip(shots, stops):
            x, y, z = map(float, shot["xyz_cm"].split(","))
            pitch, heading = map(float, shot["direction"].split(","))
            require(0 < float(shot["fov"]) < 180 and math.isfinite(x+y+z+pitch+heading)
                    and abs(math.remainder(heading-float(stop["yaw"]), 360)) <= 2., "view mismatch")
    edges = [r for k, r in events if k == "EDGE"]
    previous = -1.
    def position(point, expected):
        error = math.hypot(float(point["x"])-int(expected["X"]), float(point["y"])-int(expected["Y"]))
        return error <= .301 and abs(float(point["feet"])-float(expected["GroundM"])) <= .351
    for edge, row in zip(edges, rows):
        require(float(edge["t"]) > previous and position(edge, row), f"invalid start of {edge['to']}")
        previous = float(edge["t"])
    require(previous < float(end["t"]), "invalid clock")
    mix = []
    for kind, event in events:
        if kind == "READY":
            mix = []
        if kind == "MIX":
            mix.append(event)
        if kind != "STOP":
            continue
        r = stops.index(event)
        require(int(event["stop"]) == (4-r if reverse == "1" else r), "station sequence")
        row = rows[-1-int(event["vertex"]) if reverse == "1" else int(event["vertex"])]
        require(position(event, row) and event["projected"] == "NA", "footing or canopy provenance")
        yaw = row["ReverseYawDeg" if reverse == "1" else "ForwardYawDeg"]
        if yaw:
            require(abs(math.remainder(float(event["yaw"])-int(yaw), 360)) <= 2., "view heading")
        if vale:
            require(event["vale"] == "1", "Vale witness missing")
        if sound is not None:
            def local(m):
                x, y = map(float, m["xy"].split(","))
                return math.hypot(x-int(row["X"]), y-int(row["Y"])) <= .31
            near = [m for m in mix if local(m)]
            require(near and all(m["trial"] == sound and m["windPlaying"] == m["surfPlaying"] == "1"
                        and 0 < float(m["windGain"]) <= 2.3 and 0 < float(m["surfGain"]) <= 2.3
                        for m in near), f"missing active station mix {row['Index']}")
        mix = []
    if deposits is not None:
        bound = [v for k, v in events[:events.index(("BEGIN", begin))]
                 if k == "DEPOSITS" and v["digest"] == digest and v["parents"] == begin["parents"]]
        require(bound and bound[-1]["trial"] == deposits and bound[-1]["bound"] == "1" and
                re.fullmatch("[0-9a-f]{8}", bound[-1]["crc"]), "missing bound RGBA receipt")
        require(not any(k == "DEPOSITS" for k, _ in events[events.index(("BEGIN", begin)):]),
                "floor rebound during survey")
    return digest, survey, reverse, n*4


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log", type=Path)
    p.add_argument("--stations", type=Path, default=Path(__file__).with_name("Stations.csv"))
    p.add_argument("--sound", choices=["0", "1"])
    p.add_argument("--deposits", choices=["0", "1"])
    p.add_argument("--vale", action="store_true")
    p.add_argument("--views", action="store_true")
    a = p.parse_args()
    with a.log.open(encoding="utf-8-sig", errors="replace") as log:
        print("V15 checked", inspect(log, a.stations, a.sound, a.deposits, a.vale, a.views),
              "sound", a.sound, "deposits", a.deposits, "vale", a.vale, "views", a.views)
