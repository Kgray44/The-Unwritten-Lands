"""Check four independent standalone sessions in chronological stock / reuse / reuse / stock order.

Report earlier and later populated arrivals beyond the two observed controls.
No performance, rendered, cache causality or network verdict follows.
"""
import argparse
import json
import math
import sys

from . import TurnCompare as C
from .MeadowForecast import TILE
from .TurnForecast import decode


def footprint(sample, key):
    """Distance to the nominal XY cell and angle to its center. No plant bounds."""
    _,x,y,yaw,_ = sample
    dx,dy = ((coord+.5)*TILE-eye for coord,eye in zip(decode(key),(x,y),strict=True))
    gap = math.hypot(max(0,abs(dx)-TILE/2), max(0,abs(dy)-TILE/2))
    angle = C.T.yaw_error(math.degrees(math.atan2(dy,dx)),yaw) if dx or dy else None
    return round(gap,1), round(angle,2) if angle is not None else None


def envelope(samples, populations=None):
    histories = [C.lifetimes(s) for s in samples]
    C.require(len(histories) == 4)
    groups = dict(earlier=0, inside=0, later=0, mixed=0)
    windows = {}
    unpaired = opening = 0
    for key in set().union(*histories):
        chains = [d.get(key,[]) for d in histories]
        if len({len(chain) for chain in chains}) != 1:
            unpaired += 1
            continue
        visits = list(zip(*chains,strict=True))
        if any(max(x for x,_ in v) >= min(y for _,y in v)
               or len({x == 0 for x,_ in v}) != 1 for v in visits):
            unpaired += 1
            continue
        for visit in visits:
            a,b,c,d = (x for x,_ in visit)
            if a == 0:
                opening += 1
                continue
            first,last = sorted((a,d))
            if max(b,c) < first:
                groups["earlier"] += 1
            elif min(b,c) > last:
                groups["later"] += 1
                # Review the full span, ordered by the shortest common delay.
                k = (last,min(b,c),max(b,c))
                windows.setdefault(k,[]).append(key)
            elif first <= min(b,c) and max(b,c) <= last:
                groups["inside"] += 1
            else:
                groups["mixed"] += 1
    review = []
    for a,b,c in sorted(windows,key=lambda w:(w[0]-w[1],w)):
        keys = windows[a,b,c]
        # Both reuse arms still lack these additions at b-1. The closest
        # rectangle may be empty there. Never infer popping or visibility.
        cells = [footprint(samples[0][b-1],key) for key in keys]
        review.append(dict(last_stock=a,first_reuse=b,last_reuse=c,batches=len(keys),
                           plants=sum(populations[k] for k in keys) if populations is not None else None,
                           inspect_tick=b-1,nearest_xy_cell_cm=min(d for d,_ in cells),
                           min_center_angle_deg=min((v for _,v in cells if v is not None),default=None)))
    return dict(opening=opening,unpaired_keys=unpaired,arrivals=groups,late_windows=review)


def check_windows(records,revision):
    C.require(len(records)==4)
    for r in records:
        C.R.released(r,revision)
        C.require(r["owner"]=="core" and r["job"]=="o11-integration")
    C.require(len({r["child"] for r in records})==4 and
              all(a["finished"] <= b["started"] for a,b in zip(records,records[1:])))


def evaluate(runs):
    C.require([a["storage"] for a in runs]==["stock","reuse","reuse","stock"])
    C.require(all(a["arm"]=="work" and a["native"] for a in runs))
    a1,b1,b2,a2 = runs
    comparisons = []
    for x,y in ((a1,b1),(a2,b2),(a1,a2),(b1,b2)):
        comp = C.compare(x,y,"core")
        C.require(comp["same_recorded_camera_and_movement"] and comp["native"]["same_key_populations"])
        comparisons.append({k:comp[k] for k in ("observations_match","path","intervals","schedule_drift")})
    outcome = envelope([r["samples"] for r in runs], C.populations(C.schedule(a1)))
    observations = []
    for arm in runs:
        work = arm["report"]["work"]
        full = arm["retention"]["models"][1]
        observed = arm["retention"]["checked_reuse"]
        C.require(observed == (arm["storage"]=="reuse"))
        observations.append(dict(storage=arm["storage"], samples=work["updates"], scans=work["scans"],
                                 stages_ns=work["stages"], above_1500us=work["updates_above_1500us"],
                                 matched_reports=full["checked_reports"], ttl_s=full["ttl_s"],
                                 sensitivity=arm["retention"]["sensitivity"],
                                 return_ages=arm["retention"]["return_ages"],
                                 observed_reuse=arm["report"].get("reuse")))
    return dict(integration_only=True, timings_qualified=False, rendered_equivalence=None,
                arrivals=outcome, observations=observations,
                forward=comparisons[0], reverse=comparisons[1],
                stock_repeat=comparisons[2], reuse_repeat=comparisons[3])


def crossover(sources,revision):
    check_windows([x[2] for x in sources],revision)
    return evaluate([C.acquire(*source,revision) for source in sources])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    keys = ("a1","b1","b2","a2")
    for k in keys:
        parser.add_argument("--"+k,required=True,nargs=2,metavar=("LOG","LEASE"))
    parser.add_argument("--revision",required=True)
    args = parser.parse_args()
    try:
        result = crossover([C.read(["work",*getattr(args,k)]) for k in keys],args.revision)
        print(json.dumps(result,allow_nan=False,sort_keys=True))
        return 0 if all(result[k]["observations_match"] for k in
                        ("forward","reverse","stock_repeat","reuse_repeat")) else 2
    except (OSError,ValueError,KeyError,TypeError,RecursionError,AttributeError):
        print("Rejected Windward series",file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
