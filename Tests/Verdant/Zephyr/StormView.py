"""Survey both flanks of the installed storm spruce in a fresh 24 Hz private
Wildwood session. Use the InstalledWalk flags except WarrenWalk, WarrenSigns,
WarrenCover, WarrenSight, WarrenRib and WarrenSupport. Add VerdantRoam,
WoodlandGroundPath, WarrenReserve, WoodlandSample, ZephyrTrunkAir,
ZephyrBoleOnly, ZephyrRootPad, ZephyrAudit and ZephyrStormWitness. Run 2820 frames. No pawn traversal or image verdict.
"""
from pathlib import Path
import argparse
import math
import re
import sys


def commands():
    sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Wildlife"))
    from ShelterWalk import route
    intro, rest = route("Wildwood", 2712963596, "Control").split("1060:Shot,")
    if "Genesis.WarrenWalk" not in rest:
        raise ValueError("changed shelter route")
    schedule = ["1060:Shot"]
    for start, side in [(1100, "StormLeft"), (1900, "StormRight")]:
        for offset, action in [(0, side), (28, "ZephyrStorm"), (218, "RidgeEye"),
                               (219, "Shot"), (320, "ZephyrClear"), (720, "RidgeEye"),
                               (721, "Shot")]:
            command = action if action == "Shot" else "Genesis.BookRoute " + action
            schedule.append(f"{start+offset}:{command}")
    return intro + ",".join(schedule)


def check(log):
    def need(ok, reason):
        if not ok:
            raise ValueError(reason)

    def read(name):
        return [(i, dict(pair.split("=", 1) for pair in line.split(name+" ", 1)[1].split()
                         if "=" in pair)) for i, line in enumerate(lines) if name+" " in line]

    lines = log.splitlines()
    [(a, foot)], [(b, storm)], [(c, body)] = map(read, ["WOODLAND_FOOTING", "WOODLAND_STORM", "WOODLAND_BODY"])
    generation = body["generation"]
    event = "9537249463940356182"
    need(a < b < c and int(generation) > int(body["source"]) > 0 and
         body["installed"] == "1" and body["version"] == "3303" and
         body["stamp"] == "935b84b7db428fe9", "installation")
    need(foot["generation"] == storm["generation"] == generation and foot["ok"] == "1"
         and storm["linked"] == "1" and storm["event"] == event and
         storm["standing"] == "876186304598", "forest pair")
    views, sites, eyes, frames = map(read, ["WOODLAND_VIEW", "REGION_SITE", "RIDGE_EYE", "ZEPHYR_STORM"])
    need(len(views) == len(sites) == 2 and len(eyes) == 4, "required views")
    need(views[0][1]["item"] == views[1][1]["item"] and int(views[0][1]["item"]) >= 0, "log instance")
    need(sites[0][1]["target"] == sites[1][1]["target"] and sites[0][1]["xyz"] != sites[1][1]["xyz"], "paired eyes")

    def frame(k):
        match = re.search(r"\]\[\s*(\d+)\]", lines[k])
        need(match, "missing engine frame")
        return int(match[1])

    last = None
    for i, row in frames:
        need(i > c and row["generation"] == generation and row["event"] == event and
             row["roots"] == "1" and int(row["tick"]) > 0 and
             (last is None or int(row["tick"]) == last+1), "missing or stale air sample")
        last = int(row["tick"])
    results = []
    # The shower changes the key intensity and cloud cover. Compare each
    # state across the two viewpoints while keeping one sun direction.
    reference = {}
    direction = None
    for n, side in enumerate(["StormLeft", "StormRight"]):
        i, view = views[n]
        j, site = sites[n]
        stop = views[1][0] if n == 0 else len(lines)
        need(c < i < j < eyes[2*n][0] < eyes[2*n+1][0] < stop and site["name"] == side and
             site["digest"] == "845b1ddb" and int(view["side"]) == 2*n-1 and view["event"] == event and
             view["generation"] == generation and float(view["range_cm"]) > 0 and
             0 <= float(view["canopy_sun"]) <= 1, "flank")
        wet, dry = [row for _, row in eyes[2*n:2*n+2]]
        # The pilot island is axis aligned. Refuse a changed view or rotated world.
        x, y, z = [float(t)-float(p) for t, p in
                   zip(site["target"].split(","), site["xyz"].split(","), strict=True)]
        aim = (math.atan2(z, math.hypot(x, y)), math.atan2(y, x))
        for phase, eye in enumerate([wet, dry]):
            need(eye["detached"] == "1" and eye["xyz"] == site["xyz"] and
                 abs(float(eye["fov"])-83) <= .01, "render camera")
            actual = map(float, eye["direction"].split(","))
            need(all(abs(math.remainder(d-math.degrees(a), 360)) < .02
                     for d, a in zip(actual, aim, strict=True)), "eye misses trunk")
            light = [float(v) for v in eye["sun"].split(",")] + [float(eye["cloud"])]
            if direction is None:
                direction = light[:2]
            need(all(abs(a-b) <= .02 for a,b in zip(light[:2], direction, strict=True)), "sun moved")
            need(all(abs(a-b) <= limit for a,b,limit in
                     zip(light, reference.setdefault(phase, light), (.02,.02,.02,.01), strict=True)),
                 "unmatched sky")
        # Sunset.cpp sets intensity to 28% and cloud coverage to .28 at full rain.
        need(abs(float(wet["cloud"])-.28) <= .01 and float(wet["cloud"]) > float(dry["cloud"]) and
             abs(float(wet["sun"].split(",")[2])-.28*float(dry["sun"].split(",")[2])) <= .02,
             "storm response")
        need(.99 <= float(wet["rain"]) <= 1 and 0 <= float(dry["rain"]) <= .01, "rain transition")
        flank = [(k,f) for k,f in frames if j < k < stop]
        # Use the actual game tick for continuity. Log prefixes can advance
        # during a screenshot write. Require exact alignment at the four eyes.
        need(len(flank) >= 800 and int(flank[0][1]["tick"]) % 1000 == frame(j), "short flank")
        for (eye, _), offset in zip(eyes[2*n:2*n+2], (218, 720), strict=True):
            k, row = flank[offset]
            need(flank[offset-1][0] < eye < k and frame(k) == frame(eye) == int(row["tick"]) % 1000,
                 "missing air observations")
        # The second flank continues during shutdown. Compare equal durations.
        samples = [f for _,f in flank[:800]]
        results.append((side, view["canopy_sun"], len(samples),
                        {key: sum(int(f[key]) for f in samples) for key in ("lee", "retain", "colors")}))
    return results


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", type=Path)
    args = parser.parse_args()
    print(check(args.check.read_text(encoding="utf8")) if args.check else commands())
