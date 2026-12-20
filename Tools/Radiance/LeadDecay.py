"""Compare a 96-frame RQ03Hold with the same jitter phases late in the hold.

Late contrast is a within-shot control, never proof of an empty background.
Scene and output measurements remain separate. Times are not presentation.
"""
import argparse
import json
import math
from pathlib import Path
import statistics

import LeadAfter


def period(jitter):
    """Require six exact repeats or more. Do not assume the old 11-frame pattern."""
    for n in range(1,len(jitter)//6+1):
        if jitter[n:]==jitter[:-n] and len(set(jitter[:n]))==n:
            return n
    raise ValueError("no stable repeated jitter pattern")


def compare_tail(values,n):
    if n<1 or len(values)<6*n or not all(map(math.isfinite,values)):
        raise ValueError("incomplete or invalid phases")
    # Match phase from the front even if the last cycle is incomplete.
    reference = [values[i::n][-3:] for i in range(n)]
    centre = [statistics.median(group) for group in reference]
    edge = len(values)-3*n
    limit = max(abs(x-centre[i]) for i,group in enumerate(reference) for x in group)
    delta = [v-centre[i%n] for i,v in enumerate(values[:edge])]
    # A coherent signed trend at the same phases invalidates a stationary
    # interpretation of the late window, even if an earlier event was larger.
    changes = [b-a for group in reference for a,b in zip(group,group[1:])]
    drift = min(changes)>0. or max(changes)<0.
    exceed = [i for i,d in enumerate(delta) if abs(d)>limit]
    last = exceed[-1] if exceed else None
    if drift:
        state = "late_drift"
    elif last is None:
        state = "no_excess_over_late_range"
    elif edge-last-1<n:
        state = "right_censored"
    else:
        state = "returned_to_late_range"
    return dict(state=state,reference_median=statistics.median(centre),
                late_max_deviation=limit,late_median_step=statistics.median(changes),
                first_delta=delta[0],initial_cycle_median_delta=statistics.median(delta[:n]),
                max_abs_delta=max(map(abs,delta)),last_outside_index=last,
                first_sustained_index=last+1 if state=="returned_to_late_range" else None)


def analyse(arm):
    first,end = arm["delete"],arm["undo"]
    if end-first!=96 or any(len(arm[k])!=100 for k in ("steps","jitter","submission_ms")):
        raise ValueError("need the four-second RQ03Hold route")
    steps = arm["steps"][4:]
    if any(not math.isclose(dt,1/24,abs_tol=1.e-7) for dt in steps):
        raise ValueError("need 24 Hz simulation")
    n = period(arm["jitter"][4:])
    def timing(i):
        if i is None:
            return None
        return dict(frame=first+i,ticks_after_installed=i+1,
                    simulated_ms=round(1000*sum(steps[:i+1]),3),
                    submitted_ms=arm["submission_ms"][4+i])

    def channel(values):
        if len(values)!=96:
            raise ValueError("incomplete series")
        row = compare_tail(values,n)
        row["last_outside"] = timing(row.pop("last_outside_index"))
        row["first_sustained"] = timing(row.pop("first_sustained_index"))
        return row

    result = dict(run=arm["run"],bound=arm["bound"],switches=arm["switches"],
                  period=n,reference_first=end-3*n,reference_last=end-1,
                  last_sample=timing(95),line={},stripes={})
    for i in LeadAfter.SPOTS:
        pairs = arm["contrast"][i][4:]
        result["line"][i] = {name:channel([p[k] for p in pairs])
                             for k,name in enumerate(("red_minus_green","brightness"))}
    stripes = arm["stripes"]
    if stripes is None or [p["f"] for p in stripes]!=list(range(first-4,end)):
        raise ValueError("need complete paired scene and output samples")
    for i,site in ((18,"A"),(20,"B")):
        result["stripes"][i] = {}
        for stage in ("scene","output"):
            values = [p[site][stage] for p in stripes[4:]]
            result["stripes"][i][stage] = dict(
                contrast=channel([p["delta"] for p in values]),
                flanks=channel([p["flanks"] for p in values]))
    return result


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("root",type=Path)
    cli.add_argument("control")
    cli.add_argument("trial",nargs="?")
    args = cli.parse_args()
    try:
        a=LeadAfter.measure(args.root,args.control)
        results=[analyse(a)]
        if args.trial:
            b=LeadAfter.measure(args.root,args.trial)
            LeadAfter.compare(a,b)
            results.append(analyse(b))
        print(json.dumps(results,indent=2,allow_nan=False))
    except (ValueError,KeyError,OSError) as exc:
        cli.error(f"unusable long Workshop hold ({exc})")
