"""Validate one private native V15 log against the frozen journey. No game writes."""
import argparse
import csv
import math
import re
from pathlib import Path
import wave
from array import array
import sys


def require(value, error):
    if not value:
        raise ValueError(error)


def field(line):
    return dict(re.findall(r"(\w+)=([^\s]+)", line))


def panorama(lines):
    """Check capture requests only. Judge the actual sky and sightlines in the images."""
    frames = [field(s) for s in lines if re.search(r"\b(?:V15|DEEP)_VIEW ", s)]
    require(len(frames) == 25, "expected five views at each stop")
    seen = set()
    for i in range(0, 25, 5):
        front = frames[i]
        stop = int(front["stop"])
        require(0 <= stop < 5 and stop not in seen, "repeated station")
        seen.add(stop)
        front_eye = tuple(map(float, front["xyz_cm"].split(",")))
        yaw = float(front["direction"].split(",")[1])
        for k, turn in enumerate((0, 0, 90, 180, 270)):
            f = frames[i+k]
            eye = tuple(map(float, f["xyz_cm"].split(",")))
            pitch, heading = map(float, f["direction"].split(","))
            require(int(f["stop"]) == stop and int(f.get("view", "0")) == k, "unordered view")
            # The actual first-person eye follows a short yaw arc about the capsule.
            # Infer its pivot from the opposing level views, then verify the full arc.
            back = tuple(map(float, frames[i+3]["xyz_cm"].split(",")))
            require(len(front_eye) == len(back) == len(eye) == 3, "invalid origin")
            pivot = tuple((a+b)*.5 for a, b in zip(front_eye, back))
            lead = math.dist(pivot, front_eye)
            angle = math.radians(heading)
            expected = (pivot[0]+lead*math.cos(angle), pivot[1]+lead*math.sin(angle), pivot[2])
            require(lead <= 33.01 and math.dist(expected, eye) <= 4.02 and
                    f["fov"] == front["fov"] and 0 < float(f["fov"]) < 180, "eye or lens changed")
            require(abs(pitch-(88 if k == 1 else 0)) <= 1.51 and
                    abs(math.remainder(heading-yaw-turn, 360)) <= 2., "view angle")
    return frames


def rows_for(stations, digest, survey):
    with stations.open(newline="", encoding="utf-8-sig") as data:
        rows = [r for r in csv.DictReader(data) if r["Digest"] == digest and r["Survey"] == survey]
    require(rows and len(rows) > 1, "missing signed survey")
    return rows


def north_study(rows):
    """Separate 312 m Wildwood arm. Never re-label the original or estimate new canopy."""
    require(len(rows) == 77 and rows[0]["Digest"] == "845b1ddb" and rows[0]["Survey"] == "0" and
            [(r["X"], r["Y"]) for r in rows[64:67]] == [("72", "36"), ("76", "36"), ("80", "36")],
            "wrong survey for north study")
    insert = [dict(X=str(x), Y="40", GroundM=z, Station="") for x, z in
              [(72, "33.57"), (76, "35.32"), (80, "37.00")]]
    return [dict(r, Index=str(i)) for i, r in enumerate(rows[:65] + insert + rows[66:])]


def recording(folder, name):
    path = folder / (name + ".wav")
    with wave.open(str(path), "rb") as audio:
        rate, frames = audio.getframerate(), audio.getnframes()
        require(audio.getsampwidth() == 2 and 1 <= audio.getnchannels() <= 8 and 16000 <= rate <= 96000
                and 4.85 <= frames/rate <= 5.40, "unexpected WAV format or duration")
        values = array("h", audio.readframes(frames))
        if sys.byteorder != "little":
            values.byteswap()
        require(len(values) == frames*audio.getnchannels(), "truncated WAV")
        peak = max(map(abs, values))
        rms = math.sqrt(sum(x*x for x in values)/len(values))
        require(peak < 32767 and rms > 1., "clipped or effectively silent recording")
        print(name, "peak", peak, "rms", round(rms, 2))


def inspect(lines, stations, sound=None, deposits=None, vale=False, views=False, grouped=None, audio=None, north=False, timber=None, shelf=False):
    """A begin, one completed traversal and no missing or shuffled edge targets."""
    if timber is not None:
        require(sound in (None, "0") and timber in ("0", "1"), "incompatible mix selection")
        sound = "0"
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
    require(not (shelf and north), "multiple route arms")
    side = "3" if shelf else "1" if north else "0"
    require(begin.get("side", "0") == side, "different route arm")
    if north or shelf:
        veto = only("PINCH")
        require(veto["side"] == side and veto["veto"] == "0" and 0 < float(veto["maxGrade"]) <= .80,
                "missing dry bypass mask")
        if shelf:
            from Shelf import shelf_study
            rows = shelf_study(rows)
        else:
            rows = north_study(rows)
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
    if grouped is not None:
        require(all(v.get("grouped") == grouped for v in stops), "stand treatment mismatch")
    if audio is not None:
        clips = [r for k, r in events if k == "EXPORT"]
        require(len(clips) == len(stops), "missing audio request")
        for clip, stop in zip(clips, stops):
            expected = f"{digest}-{survey}-{reverse}-{stop['vertex']}"
            if north or shelf:
                expected += "-side" + side
            require(clip["name"] == expected and clip["keep"] == "1" and
                    5 <= float(clip["seconds"]) <= 5.25, "audio stop mismatch")
            recording(audio, expected)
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
            require(near and all(m["trial"] == sound and (timber is None or m.get("timber") == timber)
                        and m["windPlaying"] == m["surfPlaying"] == "1"
                        and (grouped is None or m.get("grouped") == (grouped if sound == "1" else "0"))
                        and 0 < float(m["windGain"]) <= 2.3 and 0 < float(m["surfGain"]) <= 2.3
                        for m in near), f"missing active station mix {row['Index']}")
        mix = []
    if deposits is not None:
        bound = [v for k, v in events[:events.index(("BEGIN", begin))]
                 if k == "DEPOSITS" and v["digest"] == digest and v["parents"] == begin["parents"]]
        require(bound and bound[-1]["trial"] == deposits and bound[-1]["bound"] == "1" and
                re.fullmatch("[0-9a-f]{8}", bound[-1]["crc"]), "missing bound RGBA receipt")
        if grouped is not None:
            require(bound[-1].get("grouped") == (grouped if deposits == "1" else "0"), "deposit arm mismatch")
        require(not any(k == "DEPOSITS" for k, _ in events[events.index(("BEGIN", begin)):]),
                "floor rebound during survey")
    return digest, survey, reverse, n*4


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log", type=Path)
    p.add_argument("--stations", type=Path, default=Path(__file__).with_name("Stations.csv"))
    p.add_argument("--sound", choices=["0", "1"])
    p.add_argument("--timber", choices=["0", "1"], help="require control or ordinary Wildwood shelter mix")
    p.add_argument("--deposits", choices=["0", "1"])
    p.add_argument("--vale", action="store_true")
    p.add_argument("--views", action="store_true")
    p.add_argument("--panorama", action="store_true")
    p.add_argument("--grouped", choices=["0", "1"])
    p.add_argument("--audio", type=Path)
    p.add_argument("--shelf", action="store_true", help="check the 320 m shelf route with the original five stations")
    p.add_argument("--north", action="store_true", help="require the separate Spring140C north study")
    a = p.parse_args()
    with a.log.open(encoding="utf-8-sig", errors="replace") as log:
        if a.panorama:
            panorama(log)
            log.seek(0)
            a.views = True
        print("V15 checked", inspect(log, a.stations, a.sound, a.deposits, a.vale, a.views, a.grouped, a.audio, a.north, a.timber, a.shelf),
              "sound", a.sound, "timber", a.timber, "deposits", a.deposits, "vale", a.vale, "views", a.views, "north", a.north, "shelf", a.shelf)
