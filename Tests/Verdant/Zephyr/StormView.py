"""Survey both flanks of the installed storm spruce in a fresh 24 Hz private
Wildwood session. Use the InstalledWalk flags except WarrenWalk, WarrenSigns,
WarrenCover, WarrenSight, WarrenRib and WarrenSupport. Add VerdantRoam,
WoodlandSample, ZephyrTrunkAir, ZephyrBoleOnly, ZephyrRootPad, ZephyrAudit and
ZephyrStormWitness. Run 2820 frames. No pawn traversal or image verdict.
"""
from pathlib import Path
import argparse
import math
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
    last = -1
    for i, row in frames:
        need(i > c and row["generation"] == generation and row["event"] == event and
             row["roots"] == "1" and int(row["tick"]) > last, "stale air sample")
        last = int(row["tick"])
    results = []
    reference = None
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
        for eye in [wet, dry]:
            need(eye["detached"] == "1" and eye["xyz"] == site["xyz"] and
                 abs(float(eye["fov"])-83) <= .01, "render camera")
            actual = map(float, eye["direction"].split(","))
            need(all(abs(math.remainder(d-math.degrees(a), 360)) < .02
                     for d, a in zip(actual, aim, strict=True)), "eye misses trunk")
            light = [float(v) for v in eye["sun"].split(",")] + [float(eye["cloud"])]
            if reference is None:
                reference = light
            need(all(abs(a-b) <= limit for a,b,limit in
                     zip(light, reference, (.02,.02,.02,.01), strict=True)), "changing sky")
        need(.99 <= float(wet["rain"]) <= 1 and 0 <= float(dry["rain"]) <= .01, "rain transition")
        samples = [f for k, f in frames if j < k < stop]
        need(len(samples) >= 2 and all(any(abs(k-eye) <= 12 for k, _ in frames)
             for eye, _ in eyes[2*n:2*n+2]), "missing air observations")
        results.append((side, view["canopy_sun"], len(samples),
                        {key: sum(int(f[key]) for f in samples) for key in ("lee", "retain", "colors")}))
    return results


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", type=Path)
    args = parser.parse_args()
    print(check(args.check.read_text(encoding="utf8")) if args.check else commands())
