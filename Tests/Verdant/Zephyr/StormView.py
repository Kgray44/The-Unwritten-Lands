"""Survey both flanks of the installed storm spruce in a fresh 24 Hz private
Wildwood session. Use the InstalledWalk flags except WarrenWalk, WarrenSigns,
WarrenCover, WarrenSight, WarrenRib and WarrenSupport. Add VerdantRoam,
WoodlandGroundPath, WarrenReserve, WoodlandSample, ZephyrTrunkAir,
ZephyrBoleOnly, ZephyrRootPad, ZephyrAudit and ZephyrStormWitness. Run 2820 frames. No pawn traversal or image verdict.
Repeat in a new profile with --reverse. Use --check STOCK --against REVERSED.
Counts are particle updates, including repeats. Last-second windows end at
left rain, left clear, right rain and right clear. Pairs count negative and
positive lateral coordinates in the tree frame. None means unobserved.
"""
from pathlib import Path
import argparse
import math
import re
import sys


def commands(reverse=False):
    sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Wildlife"))
    from ShelterWalk import route
    intro, rest = route("Wildwood", 2712963596, "Control").split("1060:Shot,")
    if "Genesis.WarrenWalk" not in rest:
        raise ValueError("changed shelter route")
    schedule = ["1060:Shot"]
    if reverse:
        schedule.append("1080:Genesis.BookRoute StormReverse")
    for start, side in [(1100, "StormLeft"), (1900, "StormRight")]:
        for offset, action in [(0, side), (28, "ZephyrStorm"), (218, "RidgeEye"),
                               (219, "Shot"), (320, "ZephyrClear"), (720, "RidgeEye"),
                               (721, "Shot")]:
            command = action if action == "Shot" else "Genesis.BookRoute " + action
            schedule.append(f"{start+offset}:{command}")
    return intro + ",".join(schedule)


def check(log, leaves=False, fitted=False, *, pine=False):
    def need(ok, reason):
        if not ok:
            raise ValueError(reason)

    def read(name):
        return [(i, dict(pair.split("=", 1) for pair in line.split(name+" ", 1)[1].split()
                         if "=" in pair)) for i, line in enumerate(lines) if name+" " in line]

    lines = log.splitlines()
    [(a, foot)], [(b, storm)], [(c, body)] = map(read, ["WOODLAND_FOOTING", "WOODLAND_STORM", "WOODLAND_BODY"])
    generation = body["generation"]
    event = "9537249463941399647" if pine else "9537249463940356182"
    need(a < b < c and int(generation) > int(body["source"]) > 0 and
         body["installed"] == "1" and body["version"] == "3303" and
         body["stamp"] == "935b84b7db428fe9", "installation")
    need(foot["generation"] == storm["generation"] == generation and foot["ok"] == "1"
         and storm["linked"] == "1" and storm["event"] == event and
         storm["standing"] == ("876185976927" if pine else "876186304598"), "forest pair")
    views, sites, eyes, frames = map(read, ["WOODLAND_VIEW", "REGION_SITE", "RIDGE_EYE", "ZEPHYR_STORM"])
    need(len(views) == len(sites) == 2 and len(eyes) == 4, "required views")
    need(views[0][1]["item"] == views[1][1]["item"] and int(views[0][1]["item"]) >= 0, "log instance")
    args,=re.findall(r'^LogInit: Command Line: (.+)$',log,re.M)
    returning=pine and "-PineReturn" in args.split()
    if returning:
        # First eye faces the rising animal, second remains on the log.
        # This pair cannot qualify an optical comparison between flanks.
        need(sites[0][1]["target"]=="-18415.31,11915.66,5875.40" and
             sites[0][1]["xyz"]=="-18125.83,12028.91,5939.69" and
             sites[1][1]["target"]=="-18552.76,12061.37,5868.62" and
             sites[1][1]["xyz"]=="-18872.35,12276.04,6000.82" and
             log.count("PINE_BANK ")==1 and not leaves and not fitted,"unconfirmed standing tree view")
    else:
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
    bark={}
    if leaves or fitted:
        need("Log file closed," in log and not re.search(
            r"Fatal error|Ensure condition|: Error:", log), "incomplete windfall walk")
        command,=re.findall(r"LogInit: Command Line: (.+)",log)
        need("-ZephyrLeafSlide" in command.split(),"wrong leaf treatment")
        need(("-ZephyrLeafFit" in command.split()) == fitted, "wrong fold treatment")
        by_tick={int(f["tick"]):k for k,f in frames}
        for k,row in read("ZEPHYR_BARK"):
            tick=int(row["tick"])
            need(row["generation"]==generation and row["event"]==event and tick not in bark and
                 tick in by_tick and by_tick.get(tick-1,c)<k<by_tick[tick] and
                 frame(k)==frame(by_tick[tick]) and (frame(k)-tick)%1000 in (0,1),
                 "stale contact")
            sliding,embedded,drawn,framed,parent=(int(row[key]) for key in
                ("sliding","embedded","drawn","framed","parent"))
            need(0<=framed<=drawn<=sliding and embedded>=0 and 0<sliding+embedded<=24 and
                 (0<parent<2**64 if framed else parent==0),"impossible particle report")
            need(int(row["fitted"])==int(fitted), "wrong contact model")
            low, high = float(row["min_mm"]), float(row["max_mm"])
            need((-0.001 <= low <= high < 1000.) if framed else low == high == -1000.,
                 "invalid vertex clearance")
            bark[tick]=(sliding,embedded,drawn,framed,parent,low,high)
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
        need(len(flank)>=800, "short flank")
        start=int(flank[0][1]["tick"])
        if pine and ("-PineChoice" in args.split() or returning):
            # The editor can advance its log prefix while mounting the draft.
            # Bind to the actual CSV command and the contiguous game samples.
            scheduled=1100+800*n
            command,=[k for k,l in enumerate(lines) if
                      f'CSVEvent "Cmd: Genesis.BookRoute {side}" [Frame {scheduled}]' in l]
            need(command<i<j<flank[0][0] and start==scheduled+1 and
                 frame(command)==start%1000 and frame(j) in (start%1000,(start+1)%1000) and
                 frame(j)==frame(flank[0][0]),"mistimed spruce survey")
            if n==0:
                delay=240 if "-PineChoice" in args.split() else 510
                ready,=[k for k,l in enumerate(lines) if
                        f"PINE_READY generation={generation} start={start+delay}" in l]
                need(command<ready<i,"missing motion clock")
        else:
            need(start%1000==frame(j),"misaligned first observation")
        for (eye, _), offset in zip(eyes[2*n:2*n+2], (218, 720), strict=True):
            k, row = flank[offset]
            need(flank[offset-1][0] < eye < k and frame(k) == frame(eye) == int(row["tick"]) % 1000,
                 "missing air observations")
        # The second flank continues during shutdown. Compare equal durations.
        samples = [f for _,f in flank[:800]]
        totals={key:sum(int(f[key]) for f in samples) for key in ("lee","retain","colors")}
        if leaves or fitted:
            # Discard the camera switch frame. A projected fan can still
            # be hidden by the log, another plant or the terrain.
            ticks=[int(f["tick"]) for f in samples[1:] if int(f["tick"]) in bark]
            projected=[t for t in ticks if bark[t][3]]
            need(projected, "no framed slide on "+side)
            for idx,key in enumerate(("slides","overlaps","drawn","framed")):
                totals[key]=sum(bark[t][idx] for t in ticks)
            totals.update(first_tick=projected[0],parent=bark[projected[0]][4],
                          min_mm=min(bark[t][5] for t in projected),
                          max_mm=max(bark[t][6] for t in projected),
                          worst_tick=max(projected,key=lambda t:bark[t][6]))
            totals["worst_offset"]=totals["worst_tick"]-int(samples[0]["tick"])
        results.append((side,view["canopy_sun"],len(samples),totals))
    return results


def film(log, fitted):
    """Bracket the worst observed vertex gap on each flank with actual shots.
    One command per CSV frame. Keep every existing command and skip occupied
    times. A replay still has to reproduce those contacts independently.
    """
    rows=check(log,True,fitted)
    events=commands().split(",")
    booked={int(item.split(":",1)[0]) for item in events}
    for start,(_,_,_,row) in zip((1100,1900),rows,strict=True):
        # The detached view is set by the first command on this flank.
        centre=start+row["worst_offset"]
        for tick in range(max(start+1,centre-4),min(start+800,centre+5)):
            if tick not in booked:
                events.append(f"{tick}:Shot")
    return ",".join(sorted(events,key=lambda e:int(e.split(":",1)[0])))


def compare(stock, reverse):
    """Compare measured particle positions in the log's frame, independent of camera side."""
    def observations(log, reversed_wind):
        summary = check(log)
        need(log.count("ZEPHYR_CONTROL reversed=1") == int(reversed_wind), "wrong control")
        if reversed_wind:
            need(log.index("ZEPHYR_CONTROL reversed=1") < log.index("WOODLAND_VIEW "), "late reversal")
        records = []
        views = []
        for line in log.splitlines():
            for tag in ("REGION_SITE ", "RIDGE_EYE ", "WOODLAND_VIEW "):
                if tag in line:
                    views.append(line.split(tag, 1)[1])
            if "ZEPHYR_STORM " in line:
                records.append(dict(t.split("=", 1) for t in line.split("ZEPHYR_STORM ", 1)[1].split()))
        need(len(records) >= 1600, "missing comparison")
        records = records[:1600]
        wind = float(records[0]["cross"])
        need(math.isfinite(wind) and abs(wind) > .12, "no crosswind")
        for row in records:
            neg, pos, hits = (int(row[key]) for key in ("neg", "pos", "lee"))
            need(abs(float(row["cross"])-wind) < .00001, "unstable wind")
            need(min(neg,pos) >= 0 and neg+pos == hits and (neg if wind>0 else pos) == 0,
                 "shelter on upwind side")
            need(0 <= float(row["peak"]) <= 1 and (float(row["peak"]) > 0) == (hits > 0),
                 "shelter magnitude")
        def counts(rows):
            return tuple(sum(int(r[key]) for r in rows) for key in ("neg", "pos"))
        windows = [counts(records[end-23:end+1]) for end in (218,720,1018,1520)]
        return views, dict(cross=wind, counts=counts(records), last_second=[w if sum(w) else None for w in windows], flanks=summary)

    def need(condition, reason):
        if not condition:
            raise ValueError(reason)
    a, x = observations(stock, False)
    b, y = observations(reverse, True)
    if a != b or abs(x["cross"]+y["cross"]) > .00001:
        raise ValueError("unmatched views or wind reversal")
    if not all(any(window for window in arm["last_second"][::2]) for arm in (x,y)):
        raise ValueError("unobserved reversal during rain")
    return x,y


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", type=Path)
    trial=parser.add_mutually_exclusive_group()
    trial.add_argument("--fitted", action="store_true",
                       help="check the -ZephyrLeafSlide -ZephyrLeafFit treatment")
    trial.add_argument("--leaves", action="store_true",
                        help="require a projected sliding particle on each side of the same log")
    parser.add_argument("--against", type=Path, help="reversed wind run for comparison with --check")
    parser.add_argument("--film", type=Path,
                        help="emit close-spaced Shot commands for a measured --leaves or --fitted log")
    parser.add_argument("--reverse", action="store_true", help="emit the reversed wind route")
    args = parser.parse_args()
    if args.film:
        if args.against or args.check or args.reverse or not (args.leaves or args.fitted):
            parser.error("use --film LOG with exactly one of --leaves or --fitted")
        print(film(args.film.read_text(encoding="utf8"),args.fitted))
        sys.exit(0)
    if args.against and not args.check or args.reverse and args.check:
        parser.error("use --reverse to generate or --check STOCK [--against REVERSED] to read")
    if (args.leaves or args.fitted) and (not args.check or args.against):
        parser.error("use --leaves or --fitted with --check on one -ZephyrLeafSlide log")
    if args.check:
        stock = args.check.read_text(encoding="utf8")
        print(compare(stock, args.against.read_text(encoding="utf8")) if args.against else check(stock,args.leaves,args.fitted))
    else:
        print(commands(args.reverse))
