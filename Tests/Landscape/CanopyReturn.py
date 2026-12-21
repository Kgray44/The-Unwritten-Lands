"""Compare completed walks and, optionally, measured rooted heights against the same route."""
import argparse
import json
import math
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Tools/Radiance"))
import CanopyDepth as depth

# Keep explicit control addresses independent of a changed driver.
ROUTES = {
    1: (0, 1, 0, (80, -80), "SWSWWNNN", (0, 2, 4, 6, 8)),
    2: (11, 1, 0, (56, -76), "SSSS", (0, 1, 2, 3, 4)),
    3: (19, 0, 0, (-4, -12), "EEEEEESS", (0, 2, 4, 6, 8)),
    4: (47, 0, 3, (32, 0), "NNEENNENE", (0, 1, 3, 5, 9)),
    7: (0, 1, 0, (-312, -232), "ENNE", (0, 1, 2, 3, 4)),
    6: (0, 1, 0, (-320, -232), "EEEEEE", (0, 1, 2, 3, 6)),
    5: (94, 1, 0, (-16, -248), "SSSESENNWN", (0, 2, 5, 8, 10)),
}
STAMP = "7a44f0a524e30890"


def need(check, reason):
    if not check:
        raise ValueError(reason)


def expect(row, **items):
    for name, value in items.items():
        need(row[name] == str(value), f"{name}: expected {value}")


def angle(a, b):
    return abs((a-b+180.) % 360.-180.)


def read_walk(log):
    text = Path(log).read_text(errors="replace")
    need(text.count("LogExit: Exiting") == 1 and
         "WILDWOOD_CANOPY parents=8922 snapshot="+STAMP+" " in text and
         not re.search(r"Fatal error|Ensure condition failed|V15_(?:BLOCK|SUPPORT|OBSTACLE) |: Error:", text),
         "incomplete walk, wrong canopy or physical veto")

    def rows(tag):
        return [depth.fields(line) for line in re.findall(r"\b"+tag+r" ([^\r\n]+)", text)]

    cross, = rows("LL_CROSS")
    begin, = rows("V15_BEGIN")
    ready, = rows("V15_READY")
    end, = rows("V15_END")
    arm, back = int(cross["arm"]), int(cross["reverse"])
    first, area, side, start, moves, stops = ROUTES[arm]
    n = len(moves)
    need(back in (0, 1), "direction")
    need(cross['treatment'] in ('0','1','2','3','4','5','6'), 'invalid request')
    expect(cross, digest="845b1ddb", first=first, last=first+n)
    expect(begin, digest="845b1ddb", survey=area, reverse=back, parents=STAMP, metres=n*4, side=side)
    expect(ready, probes=16*n+1)
    expect(end, digest="845b1ddb", survey=area, reverse=back, result="complete", probe=16*n+1, visits=5)
    path = [start]
    for m in moves:
        x, y = path[-1]
        path.append((x+4*((m=="E")-(m=="W")), y+4*((m=="N")-(m=="S"))))
    order = list(range(4,-1,-1) if back else range(5))
    targets = list(range(n-1,-1,-1) if back else range(1,n+1))
    edges = rows("V15_EDGE")
    need([int(e["to"]) for e in edges] == targets, "discontinuous edge order")
    times = [float(e["t"]) for e in edges]
    need(0 < times[0] and all(x<y for x,y in zip(times,times[1:])) and
         times[-1] < float(end["t"]), "clock")
    for e, i in zip(edges, targets):
        need(math.dist((float(e["x"]),float(e["y"])),path[i+(1 if back else -1)]) <= .31,
             "edge origin")
    halted, views, deep = rows("V15_STOP"), rows("V15_VIEW"), rows("DEEP_VIEW")
    need(len(halted)==len(views)==5, "incomplete stops")
    per_stop = len(deep)//5
    need(len(deep)==5*per_stop and per_stop in (0,4,6), "incomplete panorama")
    travel = targets.copy()
    timeline = []
    for k in order:
        point = stops[k]
        target = min(n,point+1) if not back else max(0,point-1)
        while travel and ((back and travel[0]>=target) or (not back and travel[0]<=target)):
            timeline.append("EDGE")
            travel.pop(0)
        timeline.extend(("STOP","VIEW"))
    actual = re.findall(r"\bV15_(BEGIN|READY|EDGE|STOP|VIEW|END) ", text)
    need(actual==["BEGIN","READY",*timeline,"END"], "detached or reordered stops")
    for pos,k in enumerate(order):
        r = halted[pos]
        expect(r, digest="845b1ddb", survey=area, reverse=back, stop=k, vertex=stops[k])
        expect(views[pos], stop=k)
        need(math.dist((float(r["x"]),float(r["y"])),path[stops[k]]) <= .31, "missed stop")
        leg = max(stops[k]-1,0) if back else min(stops[k],n-1)
        yaw = dict(E=0,N=90,W=180,S=-90)[moves[leg]] + 180*back
        need(angle(float(r["yaw"]),yaw)<=1.1, "turn")
        need(math.isfinite(float(r["feet"])) and 0<float(views[pos]["fov"])<180, "station pose")
        for view in range(1,per_stop+1):
            expect(deep[pos*per_stop+view-1], stop=k, view=view)
    depth.crossing_route().check_crossing(text,("A","B","C","D","Check","West","Bend")[arm-1],bool(back),per_stop==0,
                                          int(cross["treatment"]),per_stop==6)
    return cross, ready, {int(r["stop"]):r for r in halted}, rows, per_stop


def return_walk(paths):
    """Two controlled directions, optionally with a separate V5 lower-floor pair."""
    need(len(paths) in (2,4), "out back [floor_out floor_back]")
    floors = []
    poses = []
    matched = {}
    controls = None
    for i,path in enumerate(paths):
        cross,ready,stations,rows,pan = read_walk(path)
        expect(cross,reverse=i%2)
        state = cross["arm"],cross["treatment"],ready,pan
        if controls is None:
            controls=state
        need(controls==state,"arm, capsule, upper request or shot sequence changed")
        poses.append(stations)
        if len(paths)==2:
            need(not rows("LL_CANOPY_FLOOR"), "use four logs for the lower comparison")
            continue
        expect(cross,treatment=0)
        depth.crossing_route().check_regions(Path(path).read_text(errors="replace"),bool(i%2),
                                             "local" if i>=2 else "control")
        # The walk tolerance permits different viewpoints. Compare each floor
        # leg only with its same-direction control, including the turned views.
        plots = rows("CANOPY_STOP")
        need([int(p["stop"]) for p in plots] == list(stations), "missing stand sample")
        for plot in plots:
            station = stations[int(plot["stop"])]
            expect(plot, digest=station["digest"], snapshot=STAMP, survey=station["survey"],
                   vertex=station["vertex"], reverse=i%2, dated=0,
                   x=round(float(station["x"])), y=round(float(station["y"])))
        views = rows("V15_VIEW") + rows("DEEP_VIEW")
        for view in views:
            depth.numbers(view["xyz_cm"], 3)
            depth.numbers(view["direction"], 2)
            need(0 < float(view["fov"]) < 180, "bad floor view")
        saved = matched.setdefault(i%2, (plots, views))
        need(saved[0] == plots, "stand changed between floor treatments")
        need(saved[1] == views, "camera changed between floor treatments")
        field, = rows("LL_CANOPY_FLOOR")
        expect(field,apply=i//2,invalid=0)
        need(int(field["tried"])==int(field["read"])>=int(field["candidate"])>0, "floor inactive")
        bias = {k:v for k,v in field.items() if k!="apply"}
        need(all(math.isfinite(float(bias[k])) for k in ("fern_bias","short_bias")), "bad bias")
        if floors:
            need(bias==floors[0][0], "different floor inputs")
        samples = rows("V15_VALE")
        need([int(r["stop"]) for r in samples]==list(stations), "missing Vale witness")
        floor={}
        for r in samples:
            k=int(r["stop"])
            expect(stations[k],vale=1)
            expect(r,digest="845b1ddb",parents=STAMP,area=stations[k]["survey"])
            counts = {}
            heights = {}
            for family in ("frond","blade","flower","rush","other"):
                count,top = map(int,r[family].split(","))
                need(count>=0 and top>=0 and (count==0)==(top==0), "invalid height sum")
                counts[family]=count
                heights[family]=top
            need(sum(counts.values())==int(r["count"]), "missing registered member")
            floor[k]=(r["anchor"],counts,heights)
        floors.append((bias,floor))
    for k in range(5):
        for stop in poses[1:]:
            need(abs(float(poses[0][k]["feet"])-float(stop[k]["feet"]))<=.70,"differing ground")
    result=dict(arm=controls[0],requested=int(controls[1]),visits=5,round_trip="separate legs")
    if floors:
        need(floors[0]==floors[1] and floors[2]==floors[3],"registered floor changed on return")
        shifts={}
        for k in range(5):
            a,b=floors[0][1][k],floors[2][1][k]
            need(a[:2]==b[:2], "anchor or species counts changed")
            shift={g:b[2][g]-a[2][g] for g in a[1]}
            need(not shift["other"] and not shift["rush"],"unrelated height changed")
            shifts[k]=shift
        need(any(any(row.values()) for row in shifts.values()), "no local change in sampled height sums")
        result["height_sum_delta_hundredth_cm"]=shifts
    return result


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("logs",nargs="+",type=Path)
    print(json.dumps(return_walk(cli.parse_args().logs),allow_nan=False))
