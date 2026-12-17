"""Follow individual surface flecks through the two fixed-lens Windward turns."""
from collections import defaultdict
from math import hypot, isfinite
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


def batch(log,baseline=None):
    if "-CheckFleckWater" not in log or any(error in log for error in (
            "Ensure condition failed","Fleck water mismatch","Fatal error","LogPython: Error:")):
        raise ValueError("Missing or failed exact comparison")
    batches=[(float(t),float(wet),int(n)) for t,wet,n in re.findall(
        r"GENESIS_FOAM_BATCH t=([.\d]+) wet=([.\d]+) probes=(\d+)",log)]
    if len(batches)<3000 or any(not 0.<=wet<=1. or not 1<=n<=390 for _,wet,n in batches):
        raise ValueError("Unexpected sampling count or wetness")
    actions=re.findall(r"GENESIS_FLECK_WEATHER t=([.\d]+) target=([^ ]+)",log)
    if baseline is not None:
        if actions or "-FleckShower" in log:
            raise ValueError("Need a matching dry run")
        def trace(data):
            return [line.split("GENESIS_FLECK ")[1] for line in data.splitlines() if "GENESIS_FLECK " in line]
        reference,trial=trace(baseline),trace(log)
        if len(reference)<5000 or trial!=reference:
            raise ValueError("Different trajectory samples")
    else:
        if [a for _,a in actions]!=["1.0","0.12","0.88","mouth","0.0","1.0","0.0","ford"]:
            raise ValueError("Missing interrupted rain schedule")
        for (a,_),(b,_) in zip(actions,actions[1:]):
            window=[v for t,v,_ in batches if float(a)+.35<t<float(b)]
            if len(window)<20 or max(window)==min(window):
                raise ValueError(f"Missing wetness transition after {a}")
    return f"PASS {sum(n for _,_,n in batches)} queries in {len(batches)} batches, max {max(n for _,_,n in batches)}"


def inspect(log):
    if "GENESIS_FOAM_CONTROL PASS" in log:
        if tracks(log) or log.count(" control=1")<10:
            raise ValueError("Invalid disabled layer")
        return "PASS foam disabled"
    proof=check(log)
    shots=re.findall(r"GENESIS_FOAM_VIEW (\w+) t=([.\d]+)",log)
    if len(shots)!=14 or log.count(" control=0")<14:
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
            f"longest sampled displacement {distance:.1f} cm over {duration:.2f} s (id {ident})")


if __name__=="__main__":
    data=Path(sys.argv[1]).read_text(errors="replace")
    print(inspect(data))
    if "-FleckShower" in data or len(sys.argv)>2:
        print(batch(data,Path(sys.argv[2]).read_text(errors="replace") if len(sys.argv)>2 else None))
