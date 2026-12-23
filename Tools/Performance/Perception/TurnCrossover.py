"""Check four independent sessions in chronological stock / candidate / candidate / stock order.

Use --bed-proof with the fine-node-only trial, supplying a separate
closed placement proof at the same revision. The older transform trial
uses an explicit -MeadowReuse candidate and no supplementary proof.

Report earlier and later populated arrivals beyond the two observed controls.
No performance, rendered, cache causality or network verdict follows.
"""
import argparse
from collections import Counter
from itertools import combinations
from statistics import median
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


def visits(run):
    """Disaggregate cumulative counters without guessing which tile hit.

    At most four arrivals per update. Keep all subsets consistent with
    the increment in batch and plant totals. No inference from duration.
    """
    reports = run["cache_reports"]
    C.require((reports is not None)==(run["storage"]=="reuse"))
    first = C.tick_at(run["start"])
    hits = plants = 0
    seen = Counter()
    result = {}
    for row in run["native"]:
        t = C.tick_at(row["game"])-first
        entries = row["added"]
        if not entries or t>C.T.TOTAL:
            continue
        C.require(1 <= len(entries) <= 4)
        h,n = reports[row["seq"]][:2] if reports is not None else (0,0)
        candidates = [(k,count) for k,count,*_ in entries if count and seen[k]]
        C.require(0 <= h-hits <= len(candidates) and plants <= n)
        choices = [dict(group) for group in combinations(candidates,h-hits)
                   if sum(count for _,count in group)==n-plants]
        C.require(choices)
        for key,count,_,_,_,ns in entries:
            if t>0:
                possibilities = {key in group for group in choices}
                if not count:
                    mode = "bare"
                elif not seen[key]:
                    mode = "first"
                elif len(possibilities)>1:
                    mode = "ambiguous"
                else:
                    mode = "hit" if True in possibilities else "regenerated"
                result[key,seen[key]] = (count,ns,mode,t)
            seen[key] += 1
        hits,plants = h,n
    return result


def placement(stock,reuse):
    """Pairs only measured placements of equal keys with the same visit ordinal."""
    C.require(stock["storage"]=="stock" and reuse["storage"]=="reuse")
    a,b = visits(stock),visits(reuse)
    if a.keys()!=b.keys() or any(a[k][0]!=b[k][0] for k in a):
        return None
    groups = {}
    for mode in ("first","hit","regenerated","bare","ambiguous"):
        keys = [k for k in b if b[k][2]==mode]
        if not keys:
            continue
        def summary(rows):
            values = [rows[k][1] for k in keys]
            return dict(sum_ns=sum(values),median_ns=median(values),peak_ns=max(values))
        groups[mode] = dict(batches=len(keys),plants=sum(b[k][0] for k in keys),
                            equal_arrival_ticks=sum(a[k][3]==b[k][3] for k in keys),
                            lower_in_reuse_run=sum(b[k][1]<a[k][1] for k in keys),
                            stock=summary(a),reuse_run=summary(b))
    return groups


def bed_groups(left,right,checks):
    """Use a separate proof to mark tiles, never its durations.

    Pair each measured visit only within its leg. Keep unequal arrival
    ticks visible. Leave missing/mismatched visits out of both groups.
    """
    valid = []
    for visit in left.keys() & right.keys():
        a,b = left[visit],right[visit]
        C.require(visit[0] in checks and a[2]!="hit" and b[2]!="hit")
        if a[0]==b[0] and (a[3]-1)//C.T.LEG==(b[3]-1)//C.T.LEG:
            valid.append(visit)

    def costs(keys):
        return dict(visits=len(keys),plants=sum(left[k][0] for k in keys),
                    stock_ns=sum(left[k][1] for k in keys),bed_ns=sum(right[k][1] for k in keys),
                    lower_with_bed=sum(left[k][1]>right[k][1] for k in keys))

    result = dict(unmatched_stock=len(left)-len(valid),unmatched_bed=len(right)-len(valid))
    for checked,name in ((True,"fine"),(False,"control")):
        keys = [k for k in valid if bool(checks[k[0]])==checked]
        result[name] = dict(all=costs(keys),
                            same_tick=costs([k for k in keys if left[k][3]==right[k][3]]))
    return result


def bed_trial(proof,runs):
    C.require(proof["arm"]=="proof" and proof["local_bed"] is True)
    C.require([a["storage"] for a in runs]==["stock","bed","bed","stock"])
    checks = proof["bed_checks"]
    census = C.populations(C.schedule(proof))
    C.require(set(checks)==set(census) and any(checks.values()))
    for arm in runs:
        C.require(arm["controls"]==proof["controls"] and arm["arm"]=="work" and
                  arm["report"]["release_ticks"]==proof["report"]["release_ticks"] and
                  C.motion(arm["report"]["legs"])==C.motion(proof["report"]["legs"]) and
                  all(arm["report"]["lens"][k]==proof["report"]["lens"][k]
                      for k in ("width","height","pad_cm")) and
                  C.path_drift(arm["samples"],proof["samples"])["pose_mismatches"]==0 and
                  C.populations(C.schedule(arm))==census)
    a,b,c,d = map(visits,runs)
    groups = proof["retention"]["placement"]["groups"]
    return dict(checked_keys=sum(bool(x) for x in checks.values()),total_keys=len(checks),
                proof_checks={k:v["bed_checks"] for k,v in groups.items()},
                forward=bed_groups(a,b,checks),reverse=bed_groups(d,c,checks),
                actual_lookup_hits=None, rendered_equivalence=None, timings_qualified=False)


def evaluate(runs,proof=None):
    C.require([a["storage"] for a in runs] in (["stock","reuse","reuse","stock"],["stock","bed","bed","stock"]))
    C.require(all(a["arm"]=="work" and a["native"] for a in runs))
    a1,b1,b2,a2 = runs
    comparisons = []
    for x,y in ((a1,b1),(a2,b2),(a1,a2),(b1,b2)):
        comp = C.compare(x,y,"core")
        C.require(comp["same_recorded_camera_and_movement"] and comp["native"]["same_key_populations"])
        comparisons.append({k:comp[k] for k in ("observations_match","path","intervals","schedule_drift",
                                                "changed_mechanisms")})
    outcome = envelope([r["samples"] for r in runs], C.populations(C.schedule(a1)))
    fine_only = b1["storage"]=="bed"
    C.require(fine_only==(proof is not None))
    if fine_only:
        for w in outcome["late_windows"]:
            w["first_bed"] = w.pop("first_reuse")
            w["last_bed"] = w.pop("last_reuse")
    scans = [{t:scan for t,scan,_,_ in C.schedule(r)} for r in runs]
    for w in outcome["late_windows"]:
        t = w["last_stock"]
        w["scan_at_last_stock"] = [s.get(t) for s in scans]
    observations = []
    for arm in runs:
        work = arm["report"]["work"]
        full = arm["retention"]["models"][1]
        observed = arm["retention"]["checked_reuse"]
        C.require(observed == (arm["storage"]=="reuse"))
        observations.append(dict(storage=arm["storage"], local_bed=arm["local_bed"],
                                 samples=work["updates"], scans=work["scans"],
                                 stages_ns=work["stages"], above_1500us=work["updates_above_1500us"],
                                 matched_reports=full["checked_reports"], ttl_s=full["ttl_s"],
                                 sensitivity=arm["retention"]["sensitivity"],
                                 return_ages=arm["retention"]["return_ages"],
                                 observed_reuse=arm["report"].get("reuse")))
    return dict(integration_only=True, timings_qualified=False, rendered_equivalence=None,
                arrivals=outcome, observations=observations,
                bed_trial=bed_trial(proof,runs) if fine_only else None,
                placement_ns=None if fine_only else dict(forward=placement(a1,b1),reverse=placement(a2,b2)),
                forward=comparisons[0], reverse=comparisons[1],
                stock_repeat=comparisons[2],
                **{("bed_repeat" if fine_only else "reuse_repeat"): comparisons[3]})


def sites(sources,revision,runs,result):
    """Bind CheckTurnSites.cpp to all delayed pairs on each reviewed route."""
    import re
    from . import Windward
    C.require(len(sources)==len(runs)==4)
    if revision == "c633a31ec1285e87223a91ab3f6625dbb38d03f5":
        C.require(result.get("bed_trial") is not None)
        windows = (
            (404,410,410,0,(-4,3),4328.74),
            (452,458,458,-2,(-1,0),3720.74),
            (500,506,506,-1,(-4,3),3112.74),
            (512,518,518,-2,(-3,2),2960.74),
            (1310,1316,1316,-2,(-4,3),1972.74),
            (1358,1364,1364,-4,(-1,0),1364.74),
            (1382,1388,1388,-4,(-2,1),1060.74),
        )
    else:
        C.require(revision == "68ec9032cb32685830eb9f28c6a9789324673c37" and result.get("bed_trial") is None)
        windows = ((608,614,614,-3,(-3,2),1744.74),(656,662,668,-1,(-5,4),1060.74))
    C.require(result["arrivals"]["unpaired_keys"] == 0 and result["arrivals"]["arrivals"]["later"] == 2*len(windows))
    for _,text,_ in sources:
        game = text.split("LogPlayLevel: Creating play world package:")[1]
        evidence = [C.R.ROW.fullmatch(line) for line in game.splitlines()
                    if re.search("GENESIS_(?:STONES|GROVE SM_BoulderFit|ISLAND)",line,re.I)]
        C.require(len(evidence)==3)
        for row,pattern in zip(evidence,Windward.BUILD[-3:],strict=True):
            C.require(row and row[2]=="LogTemp: Display" and re.fullmatch(pattern,row[3]))
        C.require(game.index("GENESIS_STONES") < game.index("GENESIS_ISLAND"))
    inputs = [run["samples"] for run in runs]
    histories = [C.lifetimes(s) for s in inputs]
    schedules = [dict((t,scan) for t,scan,_,_ in C.schedule(run)) for run in runs]
    checked = []
    for start,mid,end,x,ys,near in windows:
        for y in ys:
            key = (x+50)*101+y+51
            visits = zip(*(h[key] for h in histories),strict=True)
            C.require(sum(tuple(t for t,_ in visit)==(start,mid,end,start) for visit in visits)==1)
        for samples in inputs:
            C.require(all(xy[2]==0 and xy[1]>=near for xy in samples[start:end]))
            C.require(samples[end-1][1]==near)
        C.require([s[start] for s in schedules]==[1,0,0,1])
        C.require(all(s[start-6] for s in schedules[1:3]))
        flag = "both_bed_skipped_opening_scan" if result.get("bed_trial") is not None else "both_reuse_skipped_opening_scan"
        checked.append(dict(start_tick=start,exclusive_end_tick=end,checked_ticks=end-start,**{flag:True}))
    return checked


def crossover(sources,revision,check_sites=False,bed_proof=None,edge_review=False):
    C.require(not edge_review or check_sites)
    windows = [x[2] for x in sources]
    check_windows(windows,revision)
    proof = None
    if bed_proof is not None:
        window = bed_proof[2]
        C.R.released(window,revision)
        C.require(window["owner"]=="core" and window["job"]=="o11-integration"
                  and all(window["child"]!=w["child"] and (window["finished"]<=w["started"]
                          or w["finished"]<=window["started"]) for w in windows))
        proof = C.acquire(*bed_proof,revision)
    runs = [C.acquire(*source,revision) for source in sources]
    result = evaluate(runs,proof)
    if check_sites:
        result["site_fixture_inputs"] = sites(sources,revision,runs,result)
        if edge_review:
            from .TurnEdge import paired
            result["edge_estimates"] = paired(runs,[C.schedule(r) for r in runs])
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    keys = ("a1","b1","b2","a2")
    for k in keys:
        parser.add_argument("--"+k,required=True,nargs=2,metavar=("LOG","LEASE"))
    parser.add_argument("--revision",required=True)
    parser.add_argument("--check-sites",action="store_true",help="verify the 68ec903 or c633a31 site fixture inputs")
    parser.add_argument("--bed-proof",nargs=2,metavar=("LOG","LEASE"))
    parser.add_argument("--edge-review",action="store_true",help="model skipped scans, requires --check-sites")
    args = parser.parse_args()
    try:
        proof = C.read(["proof",*args.bed_proof]) if args.bed_proof else None
        result = crossover([C.read(["work",*getattr(args,k)]) for k in keys],args.revision,
                           args.check_sites,proof,args.edge_review)
        print(json.dumps(result,allow_nan=False,sort_keys=True))
        repeat = "bed_repeat" if proof else "reuse_repeat"
        return 0 if all(result[k]["observations_match"] for k in
                        ("forward","reverse","stock_repeat",repeat)) else 2
    except (OSError,ValueError,KeyError,TypeError,RecursionError,AttributeError):
        print("Rejected Windward series",file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
