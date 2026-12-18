"""Replay the standalone 090 grass cache on already verified TurnWork updates.

Always charge original array capacity. The replay assumes stable generation
inputs, normal pressure and uninterrupted permission. A disagreement is
inconclusive for reuse, including when the engine correctly cleared the store.
"""
import re

from .Sleeve import ROW
from .TurnSurvey import TOTAL
from .TurnWork import require, tick_at


CAP = 1536*1024
SLOTS = 48
LIFETIME_US = 6_500_000
STATUS = re.compile(r"REUSE hits=(\d{1,4}) plants=(\d{1,8}) payload=(\d{1,10}) map=(\d{1,10}) retired=(\d{1,3})")


def status(text, native):
    """Require one ordered status after each addition-bearing native update."""
    result = {}
    next_row = 0
    pending = None
    for line in text.splitlines():
        if "GENESIS_REUSE" in line.upper():
            row = ROW.fullmatch(line)
            require(row and row[2] == "LogTemp: Display" and pending is not None)
            match = STATUS.fullmatch(row[3])
            require(match and int(row[1]) == pending)
            result[next_row] = tuple(map(int,match.groups()))
            pending = None
        elif "GENESIS_TURN_WORK" in line.upper():
            require(pending is None and next_row < len(native))
            record = native[next_row]
            next_row += 1
            require(record["seq"] == next_row)
            if record["added"]:
                pending = record["frame"] % 1000
        elif "GENESIS_TURN " in line:
            require(pending is None)
    require(result and pending is None and next_row == len(native))
    return result


def replay(native, first, slots=SLOTS, budget=CAP, reports=None, order="observed"):
    """Apply Begin, Retire, Take and Remember in the observed update order."""
    require(slots in (24,SLOTS) and budget in (0,CAP//2,CAP) and order in ("observed","ascending","descending"))
    arrays, retired = {}, {}
    charge = hits = plants = peak = max_retired = expired = evicted = refused = 0
    measured = set()
    checked = 0

    def discard():
        nonlocal charge
        key = next(iter(retired))
        retired.pop(key)
        charge -= arrays.pop(key)[1]

    for record in native:
        t = tick_at(record["game"])-first
        now = record["wall_us"]
        while retired and next(iter(retired.values())) < now:
            discard()
            expired += 1
        removed = record["removed"]
        if order != "observed":
            removed = sorted(removed,reverse=order == "descending")
        for key in removed:
            if key not in arrays:
                continue
            require(key not in retired)
            if len(retired) == slots:
                discard()
                evicted += 1
            retired[key] = now+LIFETIME_US
            max_retired = max(max_retired,len(retired))
        for key,count,_,size,_,_ in record["added"]:
            if key in retired:
                retired.pop(key)
                require(arrays.pop(key) == (count,size))
                charge -= size
                hits += 1
                plants += count
                if 0 < t <= TOTAL:
                    measured.add((t,key,count))
            require(key not in arrays)
            if not count:
                continue
            if size <= budget:
                while retired and (charge+size > budget or len(arrays) >= 176+slots):
                    discard()
                    evicted += 1
                if charge+size <= budget and len(arrays) < 176+slots:
                    charge += size
                    arrays[key] = (count,size)
                    peak = max(peak,charge)
                    continue
            refused += 1
        require(charge == sum(v[1] for v in arrays.values()) <= budget and len(retired) <= slots)
        if reports is not None and record["added"]:
            a,b,payload,map_bytes,n = reports[record["seq"]]
            require((a,b,payload,n) == (hits,plants,charge,len(retired)))
            require(not payload or map_bytes > 0)
            checked += 1
    require(reports is None or checked == len(reports))
    return dict(slots=slots, budget_bytes=budget, measured_hits=len(measured),
                measured_plants=sum(item[2] for item in measured), peak_payload_bytes=peak,
                peak_retired=max_retired, expired=expired, evicted=evicted, refused=refused,
                checked_reports=checked), measured


def study(native, start, reports=None):
    first = tick_at(start)
    results = []
    for slots,budget in ((24,CAP),(48,CAP),(48,CAP//2),(48,0)):
        live = reports if (slots,budget)==(SLOTS,CAP) else None
        result, baseline = replay(native, first, slots, budget, live)
        for permutation in ("ascending","descending"):
            _,hits = replay(native, first, slots, budget, order=permutation)
            result[permutation+"_hits"] = len(hits)
            result[permutation+"_changed_decisions"] = len(hits ^ baseline)
        results.append(result)
    snapshots = None
    if reports:
        snapshots = dict(peak_payload_bytes=max(s[2] for s in reports.values()),
                         peak_map_bytes=max(s[3] for s in reports.values()),
                         peak_retired=max(s[4] for s in reports.values()))
    return dict(models=results, checked_reuse=reports is not None, observed_at_addition=snapshots,
                measured_savings_ms=None)
