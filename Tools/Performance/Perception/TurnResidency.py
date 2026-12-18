"""Replay the standalone 090 grass cache on already verified TurnWork updates.

Always charge original array capacity. The replay assumes stable generation
inputs, normal pressure and uninterrupted permission. A disagreement is
inconclusive for reuse, including when the engine correctly cleared the store.
"""
from pathlib import Path
import re
import subprocess

from .Sleeve import ROW
from .TurnSurvey import TOTAL
from .TurnWork import require, tick_at


CAP = 1536*1024
SLOTS = 48
LIFETIME_US = 6_500_000
LONG_US = 11_000_000
COLD = ("1aaaa8a61b91a8577496c74735656b1a295c2611", "ebd4d81c4f2ef1817849e859db7a9a0cba8568b7")
WORK = ("f87c2f8db5402ff518afa2a141e2e6cd61995fcd","a22f061072780259af390815b00c018912804175")
COLD_WORK = ("36250699edcd6bb7a86d2207a81b481c5abde964","b7b71a5ecb9bef19d1d495d54969ae25db8dddfa")
BED = ("54f2f0971f11340b951a86d611d28245e5d23d5b", COLD[1])
BED_WORK = ("f5296d35d1c49fbf6d11dd3a48b9a4002b682d30","67505b745b5648093d222a05c478e65823debef3")
GROUND = {
    "Creek.cpp":"96967b06f208b49ddd6a99990b20672e7e9febdf",
    "CoastRoots.h":"fd9ee1d5e8201922a40a4b5fc85b1125eeb3f40a",
    "CoastRill.h":"4e02c11e028b08d04d986d51e4d902bf3642ff63",
}
STRATEGIES = {
    ("739d06f9cbf963b3e331579ed4466f5dbac8495f", "c9b569782e1b5308efcc0dc4323053b385d422ad"): LIFETIME_US,
    ("e41638e78150e7e79032801e9d8a60a8faa03035", "c9b569782e1b5308efcc0dc4323053b385d422ad"): LIFETIME_US,
    ("e41638e78150e7e79032801e9d8a60a8faa03035", "ebd4d81c4f2ef1817849e859db7a9a0cba8568b7"): LONG_US,
    COLD: LONG_US,
    BED: LONG_US,
}


def policy(revision):
    """Bind the observation to reviewed code, never choose a TTL by best fit."""
    require(isinstance(revision,str) and re.fullmatch("[0-9a-f]{40}",revision))
    root = "Source/UnwrittenLands/"
    island, meadow = root+"Island.cpp", root+"Meadow.cpp"
    header,work,emitter = (root+"Performance/Perception/"+p for p in
                           ("MeadowResidency.h","TurnWork.h","TurnWorkUE.h"))
    try:
        raw = subprocess.check_output(
            ["git","--no-lazy-fetch","--no-replace-objects","ls-tree","--full-tree",revision,"--",
             island,meadow,header,work,emitter,*(root+k for k in GROUND)],
            cwd=Path(__file__).resolve().parents[3],stderr=subprocess.DEVNULL,timeout=8)
    except (OSError,subprocess.SubprocessError) as err:
        raise ValueError("Missing cache revision") from err
    pins = {}
    for line in raw.decode("ascii").splitlines():
        spec,path = line.split("\t")
        mode,kind,oid = spec.split()
        require((mode,kind)==("100644","blob") and path not in pins)
        pins[path] = oid
    require(all(pins.get(root+k)==v for k,v in GROUND.items()))
    require(pins.get(island)=="fc2e79f14cbe90ddab78860a3c391dc46c8d35b2" and len(pins)==5+len(GROUND))
    pair = pins.get(meadow),pins.get(header)
    require(pair in STRATEGIES)
    expected = {COLD:COLD_WORK, BED:BED_WORK}.get(pair,WORK)
    require((pins.get(work),pins.get(emitter)) == expected)
    return STRATEGIES[pair],{COLD:"placement", BED:"bed"}.get(pair)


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


def replay(native, first, slots=SLOTS, budget=CAP, reports=None, order="observed", *, lifetime=LIFETIME_US):
    """Apply Begin, Retire, Take and Remember in the observed update order."""
    require(slots in (24,SLOTS) and budget in (0,CAP//2,CAP) and order in ("observed","ascending","descending"))
    require(type(lifetime) is int and lifetime in (LIFETIME_US,LONG_US))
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
            retired[key] = now+lifetime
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
    return dict(slots=slots, budget_bytes=budget, ttl_s=lifetime/1e6, measured_hits=len(measured),
                measured_plants=sum(item[2] for item in measured), peak_payload_bytes=peak,
                peak_retired=max_retired, expired=expired, evicted=evicted, refused=refused,
                checked_reports=checked), measured


def ages(native,first):
    """Time from retirement to the next populated arrival, irrespective of eviction."""
    retired = {}
    wall, paced = [], []
    for r in native:
        t = tick_at(r["game"])-first
        now = r["wall_us"]
        for key in r["removed"]:
            retired[key] = (t,now)
        for key,count,*_ in r["added"]:
            prior = retired.pop(key,None)
            if prior is not None and count and 0 < t <= TOTAL:
                before,stamp = prior
                require(before < t and stamp < now)
                wall.append(now-stamp)
                paced.append(((t-before)*1_000_000+30)//60)
    return dict(populated_returns=len(wall),max_observed_us=max(wall,default=None),
                max_simulation_us=max(paced,default=None),
                beyond_11s_observed=sum(t > LONG_US for t in wall),
                beyond_11s_simulation=sum(t > LONG_US for t in paced))


def sensitivity(native, first):
    """Keep actual work fixed. Change expiry and the spacing of the same ticks only."""
    require(0 < len(native) <= 320)
    series = []
    for label,hz in (("recorded",None),("simulation_time",60)):
        rows = native if hz is None else [
            r | dict(wall_us=(tick_at(r["game"])*1_000_000+hz//2)//hz) for r in native]
        for ttl in (LIFETIME_US,LONG_US):
            data,_ = replay(rows,first,lifetime=ttl)
            series.append(dict(clock=label,ttl_s=ttl/1e6,candidate_hits=data["measured_hits"],
                               plants=data["measured_plants"],expired=data["expired"],
                               evicted=data["evicted"],peak_payload_bytes=data["peak_payload_bytes"]))
    return series


def study(native, start, reports=None, *, lifetime=LIFETIME_US):
    first = tick_at(start)
    results = []
    for slots,budget in ((24,CAP),(48,CAP),(48,CAP//2),(48,0)):
        live = reports if (slots,budget)==(SLOTS,CAP) else None
        result, baseline = replay(native, first, slots, budget, live, lifetime=lifetime)
        for permutation in ("ascending","descending"):
            _,hits = replay(native, first, slots, budget, order=permutation, lifetime=lifetime)
            result[permutation+"_hits"] = len(hits)
            result[permutation+"_changed_decisions"] = len(hits ^ baseline)
        results.append(result)
    snapshots = None
    if reports:
        snapshots = dict(peak_payload_bytes=max(s[2] for s in reports.values()),
                         peak_map_bytes=max(s[3] for s in reports.values()),
                         peak_retired=max(s[4] for s in reports.values()))
    return dict(models=results, sensitivity=sensitivity(native,first), return_ages=ages(native,first),
                checked_reuse=reports is not None, observed_at_addition=snapshots,
                measured_savings_ms=None)


def audit(source,revision):
    """Check one closed Core arm independently of any other release or build."""
    from . import TurnCompare as C
    require(source[0] in ("work","proof","demand"))
    run = C.acquire(*source,revision)
    require(run["storage"] in ("stock","reuse","bed"))
    return dict(integration_only=True,storage=run["storage"],arm=run["arm"],
                observed=run["report"].get("reuse"), clock=run["clock"],
                placement=run["report"].get("pre_submission_equality"),
                retention=run["retention"],rendered_equivalence=None)


def main():
    import argparse
    import json
    import sys
    from . import TurnCompare as C
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("arm",choices=["work","proof","demand"])
    parser.add_argument("log")
    parser.add_argument("lease")
    parser.add_argument("--revision",required=True)
    args = parser.parse_args()
    try:
        result = audit(C.read([args.arm,args.log,args.lease]),args.revision)
        print(json.dumps(result,allow_nan=False,sort_keys=True))
        return 0
    except (OSError,ValueError,KeyError,TypeError,RecursionError,AttributeError):
        print("Rejected Windward residency record",file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
