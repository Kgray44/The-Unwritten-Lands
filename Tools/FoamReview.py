"""Follow individual surface flecks through the two fixed-lens Windward turns."""
from collections import defaultdict
from math import ceil, hypot, isfinite
from pathlib import Path
import re
import sys

from FordReview import check


def tracks(log):
    groups=defaultdict(list)
    for line in log.splitlines():
        if "GENESIS_FLECK " not in line:
            continue
        row=dict(item.split("=") for item in line.split("GENESIS_FLECK ")[1].split())
        sample=tuple(float(row[k]) for k in ("t","age","x","y","z","vx","vy","fade"))
        if not all(map(isfinite,sample)) or not 0.<sample[-1]<=1. or not 0.<sample[1]<8.61:
            raise ValueError("Invalid surface sample")
        groups[int(row["id"])].append(sample)
    return groups


def drift(reference,trial):
    """Describe mismatches without accepting any tolerance for exact replay."""
    a,b=tracks(reference),tracks(trial)
    if not a or a.keys()!=b.keys():
        return "Missing or changed fleck identities"
    changed=ambient=boots=0
    peak=0.
    times=[]
    for ident,rows in a.items():
        if len(rows)!=len(b[ident]):
            return f"Different sample count for {ident}"
        for left,right in zip(rows,b[ident]):
            if left[:2]!=right[:2] or left[-1]!=right[-1]:
                return f"Different time, age or fade for {ident} at {left[0]}"
            if left==right:
                continue
            changed+=1
            boots+=ident>=2**31
            ambient+=ident<2**31
            times.append(left[0])
            peak=max(peak,hypot(*(u-v for u,v in zip(left[2:5],right[2:5]))))
    if not times:
        return "No numerical differences by identity"
    return (f"{changed} differences, boots={boots} ambient={ambient}, "
            f"t={min(times):.4f}..{max(times):.4f} max shift={peak:.6f} cm")


def batch(log,baseline=None):
    if "-CheckFleckWater" not in log or any(error in log for error in (
            "Ensure condition failed","Fleck water mismatch","Fatal error","LogPython: Error:")):
        raise ValueError("Missing or failed exact comparison")
    batches=[(float(t),float(wet),int(n)) for t,wet,n in re.findall(
        r"GENESIS_FOAM_BATCH t=([.\d]+) wet=([.\d]+) probes=(\d+)",log)]
    if len(batches)<3000 or any(not 0.<=wet<=1. or not 1<=n<=392 for _,wet,n in batches):
        raise ValueError("Unexpected sampling count or wetness")
    actions=re.findall(r"GENESIS_FLECK_WEATHER t=([.\d]+) target=([^ ]+)",log)
    if baseline is not None:
        if actions or "-FleckShower" in log:
            raise ValueError("Need a matching dry run")
        def trace(data):
            return [line.split("GENESIS_FLECK ")[1] for line in data.splitlines() if "GENESIS_FLECK " in line]
        reference,trial=trace(baseline),trace(log)
        if len(reference)<5000:
            raise ValueError("Insufficient reference samples")
        if trial!=reference:
            raise ValueError("Different trajectory samples. "+drift(baseline,log))
    else:
        if [a for _,a in actions]!=["1.0","0.12","0.88","mouth","0.0","1.0","0.0","ford"]:
            raise ValueError("Missing interrupted rain schedule")
        for (a,_),(b,_) in zip(actions,actions[1:]):
            window=[v for t,v,_ in batches if float(a)+.35<t<float(b)]
            if len(window)<20 or max(window)==min(window):
                raise ValueError(f"Missing wetness transition after {a}")
    return f"PASS {sum(n for _,_,n in batches)} queries in {len(batches)} batches, max {max(n for _,_,n in batches)}"


def distance_error(groups):
    # Compare the midpoint integrator with a separate trapezoid estimate
    # from the sparse endpoint velocities. Include impacts and reversals in
    # the tail. At low speeds the relative error is ill-conditioned.
    errors=[]
    for ident,series in groups.items():
        for a,b in zip(series,series[1:]):
            dt=b[0]-a[0]
            if not 0.<dt<=.28:
                continue
            expected=.5*dt*hypot(a[5]+b[5],a[6]+b[6])
            if expected<=8.*dt:
                continue
            actual=hypot(b[2]-a[2],b[3]-a[3])
            errors.append((abs(actual-expected)/expected,ident,a[0],expected,actual))
    if not errors:
        raise ValueError("No comparable motion")
    errors.sort()
    p95=errors[ceil(.95*len(errors))-1][0]
    p99=errors[ceil(.99*len(errors))-1][0]
    worst,key,t,want,got=errors[-1]
    result=(f"{len(errors)} intervals, distance error p95 {p95:.2%}, p99 {p99:.2%}, "
            f"worst {worst:.2%} id {key} t={t:.4f} predicted {want:.3f} observed {got:.3f} cm")
    if p95>.05 or p99>.10:
        raise ValueError(result)
    return result


def midpoints(log, *, bend=False):
    steps=defaultdict(list)
    for line in log.splitlines():
        if "GENESIS_FOAM_STEP " not in line:
            continue
        row=dict(x.split("=") for x in line.split("GENESIS_FOAM_STEP ")[1].split())
        t,dt=float(row["t"]),float(row["dt"])
        vx,vy=map(float,row["v"].split(","))
        rx,ry=map(float,row["raw"].split(","))
        if not all(map(isfinite,(t,dt,vx,vy,rx,ry))) or not 0.<dt<=.051:
            raise ValueError("Invalid midpoint")
        steps[int(row["id"])].append((t,dt,vx,vy,rx,ry))
    errors=[]
    worst_turn=None
    for ident,samples in tracks(log).items():
        if bend and ident!=87:
            continue
        if not bend and (ident<2**31 or ident%16!=8):
            continue
        for a,b in zip(samples,samples[1:]):
            # Rock clearance changes when a slot is recycled. The same turn
            # now occurs later in world time but at the same tracer age.
            if bend and (abs(a[1]-4.0167)>.0001 or abs(b[1]-4.25)>.0001):
                continue
            span=[s for s in steps[ident] if a[0]+.0001<s[0]<=b[0]+.0001]
            if bend and (len(span)!=14 or any(abs(s[1]-1/60)>.000001 for s in span)):
                raise ValueError("Expected fourteen 60 Hz steps in the ambient turn")
            time=a[0]
            for t,dt,*_ in span:
                if abs(t-time-dt)>.00015:
                    raise ValueError("Broken substep sequence")
                time=t
            if abs(time-b[0])>.00015 or not span:
                raise ValueError("Missing substep")
            x,y=b[2]-a[2],b[3]-a[3]
            def delta(i):
                return sum(s[1]*s[i] for s in span)
            error=hypot(delta(2)-x,delta(3)-y)
            errors.append(error)
            dx,dy=((a[i]+b[i])*(b[0]-a[0])*.5 for i in (5,6))
            miss=abs(hypot(dx,dy)-hypot(x,y))/max(.001,hypot(dx,dy))
            if hypot(dx,dy)>8.*(b[0]-a[0]) and (worst_turn is None or miss>worst_turn[0]):
                worst_turn=(miss,ident,a[0],hypot(x,y),hypot(delta(4),delta(5)),error)
    if not errors or worst_turn is None or max(errors)>.003 or (bend and len(errors)!=1):
        raise ValueError("No sampled motion or inconsistent integrated displacement")
    miss,key,t,observed,raw,err=worst_turn
    return (f"PASS {len(errors)} intervals, peak integrated error {max(errors):.5f} cm. "
            f"Worst endpoint estimate {miss:.2%} id {key} t={t:.4f}, observed {observed:.3f} cm, "
            f"raw at same midpoints {raw:.3f} cm, integrated error {err:.5f} cm")


def boundary(log):
    """Windward rock route. Require actual coverage of solid and transition zones."""
    def record(prefix):
        rows=[line.split(prefix)[1] for line in log.splitlines() if prefix in line]
        if len(rows)!=1:
            raise ValueError("Need one "+prefix)
        values={key:float(value) for key,value in (pair.split("=") for pair in rows[0].split())}
        if not all(isfinite(v) and v>=0 for v in values.values()):
            raise ValueError("Nonfinite or negative "+prefix)
        return values
    grid=record("GENESIS_FLOW_AUDIT ")
    current=record("GENESIS_CURRENT_BOUNDARY ")
    # Half an RG8 step per component. Preserve the original scale for
    # legacy captures and only admit the new range with its live receipt.
    unit=1.
    if "GENESIS_RAPIDS " in log:
        rapids=record("GENESIS_RAPIDS ")
        unit=rapids["unit"]
        if (rapids["active"],unit) not in {(0.,1.),(1.,1.8)}:
            raise ValueError("Unrecognized Windward encoding")
        if rapids["active"]:
            basin=record("GENESIS_BASIN ")
            if not (basin["spring"]<basin["mid"]<basin["outlet"] and
                    abs(basin["spring"]+basin["lateral"]-basin["outlet"])<2.e-6):
                raise ValueError("Disconnected runoff")
    if grid["reversed"] or grid["peak_cm_s"]>unit*hypot(200/255,200/255)+.001:
        raise ValueError("Dry grid packing mismatch")
    if not (grid["wet"]==current["samples"]>current["covered"]>=current["moving_before"]>0 and
            current["peak_before_cm_s"]>0 and current["rims"]>0):
        raise ValueError("Missing interpolated rock contact")
    if current["failures"] or current["peak_after_cm_s"] or current["error_cm_s"]>1.e-5:
        raise ValueError("Bad waterline velocity or changed surface")
    return (f'PASS {current["samples"]:.0f} wet samples, {current["covered"]:.0f} solid, '
            f'{current["rims"]:.0f} rim, peak inside {current["peak_before_cm_s"]:.5f} -> 0 cm/s')


def inspect(log):
    if "GENESIS_LEG_CONTROL PASS" in log:
        samples=tracks(log)
        if (not samples or any(k>=2**31 for k in samples) or log.count(" hidden=1")!=10 or
                "GENESIS_LEG_FOAM" not in log):
            raise ValueError("Need ambient motion and hidden leg emissions")
        return "PASS only leg flecks hidden"
    if "GENESIS_FOAM_CONTROL PASS" in log:
        if tracks(log) or log.count(" control=1")<10:
            raise ValueError("Invalid disabled layer")
        return "PASS foam disabled"
    proof=check(log)
    shots=re.findall(r"GENESIS_FOAM_VIEW (\w+) t=([.\d]+)",log)
    extra=36 if "-RibbonFilm" in log else 0
    if sum(name=="bend" for name,_ in shots)!=extra:
        raise ValueError("Missing or unexpected bend sequence")
    if len(shots)!=14+extra or log.count(" control=0")<14+extra:
        raise ValueError("Missing comparison views")
    groups=tracks(log)
    spans=[]
    continuous=0
    intervals=0
    for ident,samples in groups.items():
        first=samples[0]
        for a,b in zip(samples,samples[1:]):
            dt=b[0]-a[0]
            if dt<=0. or abs(dt-(b[1]-a[1]))>.002:
                raise ValueError(f"Clock discontinuity for {ident}")
            if dt>.28:
                first=b
                continue
            dx,dy=b[2]-a[2],b[3]-a[3]
            # The projection of motion onto the average endpoint velocity
            # should be positive on ordinary intervals away from impacts.
            vx,vy=(b[5]+a[5])*.5,(b[6]+a[6])*.5
            if hypot(vx,vy)>8.:
                intervals+=1
                if dx*vx+dy*vy>0.:
                    continuous+=1
            if first[-1]<=.15:
                first=b
            if min(first[-1],b[-1])>.15:
                spans.append((hypot(b[2]-first[2],b[3]-first[3]),ident,b[0]-first[0]))
    if intervals<100 or continuous<.98*intervals or not spans:
        raise ValueError(f"Insufficient sustained downstream or return motion {continuous}/{intervals}")
    distance,ident,duration=max(spans)
    if distance<100.:
        raise ValueError("No continuous metre-long track")
    return (f"{proof}\nPASS {len(groups)} IDs, {continuous}/{intervals} intervals follow local velocity, "
            f"longest sampled displacement {distance:.1f} cm over {duration:.2f} s (id {ident})\n"
            +distance_error(groups))


if __name__=="__main__":
    data=Path(sys.argv[1]).read_text(errors="replace")
    print(inspect(data))
    if "GENESIS_CURRENT_BOUNDARY " in data and "-FleckShower" not in data:
        print(boundary(data))
    if "-FleckSteps" in data:
        print(midpoints(data))
    if "-FleckTurn" in data:
        print(midpoints(data,bend=True))
    if "-FleckShower" in data or len(sys.argv)>2:
        print(batch(data,Path(sys.argv[2]).read_text(errors="replace") if len(sys.argv)>2 else None))
