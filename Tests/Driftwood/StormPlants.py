"""Use with the two storm views, WoodlandTimberContact and WoodlandRecovery.
A match proves submitted transforms and local readings only. No new growth,
animal occupancy, installation permissions or time sequence inferred.
"""
import argparse
from pathlib import Path
import math
from TimberContact import read, require

# Plant -> (adult, form) within four metres of this one storm log.
# WindfallScene checks this same adult at the blocked approach. Having
# its seedling here neither opens the entrance nor proves new germination.
APPROACH_MAPLE = 876186239064
LINEAGE = {
    879127709053: (876186042455,411),
    879127709085: (876186042457,411),
    879127717239: (876186107991,503),
    879127717240: (876186107991,503),
    879127717244: (876186107991,411),
    879127717273: (876186107993,503),
    879127717275: (876186107993,503),
    879127725417: (876186173526,503),
    879127725484: (876186173530,411),
    879127733646: (APPROACH_MAPLE,412),
    879127741820: (876186304599,411),
}
EXPECTED = LINEAGE.keys()


def check(log):
    result = read(log)
    world, event, _ = result["tree"]
    installed = done = False
    samples, items, packed = {}, set(), set()
    for line in log.splitlines():
        if "LogTemp: Display: " not in line:
            continue
        tag, _, data = line.split("LogTemp: Display: ",1)[1].partition(" ")
        if tag == "WOODLAND_RETIRE":
            installed = False
        if tag not in ("WOODLAND_BODY", "STORM_PLANT", "STORM_PLANTS"):
            continue
        fields = [s.split("=",1) for s in data.split() if "=" in s]
        d = dict(fields)
        require(len(fields)==len(d), "duplicate field")
        if tag == "WOODLAND_BODY":
            installed = d["generation"]
            continue
        require(installed and installed==d["generation"] and not done, "stale survey")
        if tag == "STORM_PLANTS":
            require(d["world"]==world and d["current"]=="1" and
                    d["requested"]==d["received"]==d["verified"]==str(len(EXPECTED))
                    and samples.keys()==EXPECTED, "partial or incorrect plant set")
            done = True
            continue
        plant, parent, code, slot, item, row = (int(d[k]) for k in ("id","parent","code","slot","item","row"))
        require(d["event"]==event and plant in EXPECTED and plant not in samples and parent>>32==204
                and plant!=parent and min(slot,item,row)>=0 and (slot,item) not in items
                and (slot,row) not in packed, "wrong plant or duplicate mapping")
        require(LINEAGE.get(plant)==(parent,code), "changed parent or species")
        items.add((slot,item))
        packed.add((slot,row))
        distance, gap, sun, wet = (float(d[k]) for k in ("distance_m","gap_mm","sun","wetness"))
        require(0<=distance<=4 and 0<gap<math.inf and 0<=sun<=1 and 0<=wet<=1, "invalid environment")
        samples[plant] = (code,sun,wet,gap)
    require(done, "no final plant check")
    codes, light, wetness, gaps = zip(*samples.values())
    require(codes.count(411)==5 and codes.count(412)==1 and samples[879127733646][0]==412
            and sum(codes.count(c) for c in (503,504))==5, "changed species")
    return dict(result, seedling_parent=APPROACH_MAPLE, moss=5, ferns=5, seedlings=1, canopy_sun=(min(light),max(light)),
                wetness=(min(wetness),max(wetness)), min_gap_mm=min(gaps))


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    print(check(parser.parse_args().log.read_text(encoding="utf-8-sig", errors="replace")))
