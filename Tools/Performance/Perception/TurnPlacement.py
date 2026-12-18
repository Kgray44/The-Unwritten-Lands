"""Partition verified cold placement evidence by phase, independent of its duration.

The new Development Editor proof logs cold keys immediately before their
native update. A cache hit skips the entire placement function. Exclude this
observer from performance comparisons. No claim of GPU readiness or savings.
"""
import re

from .Sleeve import ROW
from .TurnSurvey import TOTAL
from .TurnWork import tick_at, require

ITEM = re.compile(r"PLACEMENT seq=(\d{1,3}) key=(\d{1,5}) candidates=(\d{1,4}) habitat=(\d{1,4}) "
                  r"fits=(\d{1,4}) seats=(\d{1,4}) fit_ns=(\d{1,11}) seat_ns=(\d{1,11})")
WITH_BED = re.compile(ITEM.pattern+r" bed_checks=(\d{1,10})")
FIELDS = ("cold_tiles","candidates","habitat","fits","seats","fit_ns","seat_ns","other_ns")


def partition(text, native, first, hits, combined=None, *, bed_enabled=None, checks=None):
    """After TurnReceipt and full cache replay. Include bare additions."""
    fields = FIELDS if bed_enabled is None else FIELDS+("bed_checks",)
    pattern = ITEM if bed_enabled is None else WITH_BED
    groups = {key:dict.fromkeys(fields,0) for key in ("opening","first","regenerated","bare","release")}
    by_key = {}
    expected = set(hits)
    seen = set()
    pending = []
    first_visits = []
    updates = 0
    for line in text.splitlines():
        if "GENESIS_PLACEMENT" in line.upper():
            row = ROW.fullmatch(line)
            require(row and row[2]=="LogTemp: Display" and len(pending)<4)
            data = pattern.fullmatch(row[3])
            require(data)
            pending.append((int(row[1]),*map(int,data.groups())))
            continue
        if "GENESIS_TURN_WORK" not in line.upper():
            continue
        require(updates<len(native))
        record = native[updates]
        updates += 1
        t = tick_at(record["game"])-first
        require(record["seq"]==updates)
        for key,count,_,_,_,ns in record["added"]:
            hit = (t,key,count)
            if hit in expected:
                require(count and key in seen and 0<t<=TOTAL)
                expected.remove(hit)
                continue
            require(pending)
            frame,seq,code,candidates,habitat,fits,seats,fit,seat,*bed = pending.pop(0)
            if bed:
                # Each fine seat samples at least the eight footprint corners.
                # Out-of-bounds and missing faces also count as checks.
                n, = bed
                require(n==0 or (bed_enabled and seats and 8<=n<2**32))
                require(by_key.setdefault(key,n)==n)
            require((frame,seq,code)==(record["frame"]%1000,updates,key))
            require(144<=candidates<=1440 and (candidates-144)%9==0 and
                    candidates>=habitat>=fits>=seats==count and
                    (fits or not fit) and (seats or not seat) and fit+seat<=ns)
            if t<=0:
                name = "opening"
            elif t>TOTAL:
                name = "release"
            elif not count:
                name = "bare"
            else:
                name = "regenerated" if key in seen else "first"
            if name=="first":
                first_visits.append((seat,t,count,ns,record["update"]))
            seen.add(key)
            values = (1,candidates,habitat,fits,seats,fit,seat,ns-fit-seat,*bed)
            for field,value in zip(fields,values,strict=True):
                groups[name][field] += value
        require(not pending)
    require(updates==len(native) and not pending and not expected and seen)
    if bed_enabled:
        require(groups["first"]["bed_checks"]>0)
    if combined is not None:
        require(combined["includes_warmup"] is True and
                all(sum(group[k] for group in groups.values())==combined[k] for k in fields))
    if checks is not None:
        checks.update(by_key)
    # Show a bounded set of high-cost moments for review. No coordinates,
    # process IDs, raw clocks or additive credit for the enclosing update.
    top = sorted(first_visits,reverse=True)[:5]
    moments = [dict(tick=t,plants=n,seat_ns=seat,place_ns=ns,update_ns=update)
               for seat,t,n,ns,update in top]
    return dict(groups=groups,measured_reuse=len(hits),timings_qualified=False,
                first_visit_review=moments,first_visit_top_five_seat_ns=sum(v[0] for v in top))
