"""Offline rights comparison using exact V3 and V6 sweep receipts.

Run beside the three MixedSweep exports and their original group data.
Measure whole-event prefix demand before attempting a fresh regeneration.
No grant or world I/O. Never use the CSV as a runtime placement source.
"""
from collections import Counter, defaultdict
import csv
import math
from pathlib import Path
import sys


def rows(path):
    with Path(path).open(newline="", encoding="ascii") as stream:
        return list(csv.DictReader(stream))


def conflict(a, b):
    return any((x-u)**2+(y-v)**2 <= (r+s)**2
               for x,y,r in a for u,v,s in b if abs(x-u) <= r+s and abs(y-v) <= r+s)


def group(world, label):
    verdicts = rows(world+"Mixed"+label+".csv")
    parts = defaultdict(dict)
    for row in rows(world+"-"+label+".csv"):
        key = int(row["Event"])
        part = int(row["Ordinal"])
        point = tuple(float(row[k]) for k in ("X","Y","RadiusM"))
        assert part not in parts[key] and all(map(math.isfinite,point)) and 0.<point[2]<=3.
        parts[key][part] = point
    assert len(verdicts)==len(parts)==len({row["Event"] for row in verdicts})
    for row in verdicts:
        key = int(row["Event"])
        code = int(row["Form"])
        assert len(parts[key])==int(row["Parts"])
        assert int(row["Full"])<=int(row["Prefix"])<=int(row["Bands"])
        if code in (451,452):
            assert key>>32=={"Wildwood":0x845b1ddb,"Corrie":0x996ef6ce,"Ridge":0xcdc194a5}[world]
            assert ((key>>24)&255)==(0x63 if label=="Edge" else 0x60)
        else:
            assert (label, code) in (("Sweep",454),("Drift",408))
        yield (code!=454, key), row, tuple(parts[key][k] for k in sorted(parts[key]))


def select(proposals, stage):
    selected, stems = {}, set()
    for (_, key), row, disks in sorted(proposals, key=lambda p:p[0]):
        if not int(row[stage]):
            continue
        code = int(row["Form"])
        # V6 Windthrow encodes the source stem cell before the bearing.
        stem = key & 0xfffff if code in (451,452) else None
        if stem in stems or any(conflict(disks,d) for _,d in selected.values()):
            continue
        if stem is not None:
            stems.add(stem)
        selected[key] = code,disks
    return selected


def simulate(world, initial):
    original = list(group(world,"Sweep"))
    variants = list(group(world,"Edge"))
    drift = list(group(world,"Drift"))
    shoots = rows(world+"MixedEarly.csv")
    sites = [(float(r["X"]),float(r["Y"]),float(r["Crown"])+.075) for r in shoots]
    for mode, pool, stage in (("late",original,"Full"),("early",original,"Prefix"),
                              ("alternatives",original+variants,"Prefix")):
        selected = select(pool,stage)
        assert selected==select(reversed(pool),stage)
        counts = Counter(code for code,_ in selected.values())
        held = [p for _,d in selected.values() for p in d]
        buckets = Counter((int((x+512.)*.25),int((y+512.)*.25)) for x,y,_ in held)
        collide = sum(conflict([p],held) for p in sites)
        # Extra demand only. Existing prefix cells and every downstream
        # insertion MUST still pass the C++ owner's own caps at replay.
        upper = initial + len(held) + len(sites)
        assert upper<=32768 and max(buckets.values(),default=0)<128
        print(world,mode,"454/451/452",*(counts[k] for k in (454,451,452)),
              "discs",len(held),"bucket_delta",max(buckets.values(),default=0),
              "prefix_upper",upper,"early_conflicts",collide,
              "ids",",".join(str(k) for k in sorted(selected)) or "-")
        if mode=="early":
            assert len(selected)==sum(int(row["Prefix"]) for _,row,_ in original)
        # Debris is a separate final pass, never a reservation before a
        # warren, a fallen trunk or dependent growth.
        survivors = select(drift,"Full")
        clean = sum(not conflict(d,held) and not conflict(d,sites) for _,d in survivors.values())
        print("  drift groups screened against both",clean,"of",len(drift))


if __name__=="__main__":
    if len(sys.argv)!=1 or not __debug__:
        raise SystemExit("run in the isolated output folder with assertions")
    for name,n in (("Wildwood",17550),("Corrie",15403),("Ridge",16100)):
        simulate(name,n)
