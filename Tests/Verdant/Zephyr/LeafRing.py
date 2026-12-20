"""Read the same 24 Hz native fall contacts, no synthetic placement."""
import argparse
import math
from pathlib import Path
import re
import runpy
from BranchFall import downbend,need,vector

author=runpy.run_path(str(Path(__file__).resolve().parents[3]/"Tools/Verdant/LeafRing.py"))


def check_graph():
    text=author["original"](author["ROOT"]/author["INPUT"])
    shader=author["derive"](text)
    need(shader.replace(author["RING"],"")==text and shader.count("float leafAge")==1,"graph")
    try:
        author["derive"](text+" ")
    except ValueError:
        pass
    else:
        raise AssertionError("edited input")
    # At 13 cm and .36 s the crest and four widths fit the 20 cm branch.
    for length in (.05,.09,.13):
        for tick in range(361):
            age=tick*.001
            front=.32*length+.26*age
            width=.008+.009*age
            need(front+4*width<.2,"ring clipped")


def check(text,active=False):
    film,=downbend(text,True,2530)
    name="M_LeafRing" if active else "M_WhiteRun"
    need(re.findall(r"WILDWOOD_RIVER film=(\S+)",text)==[name],"wrong film")
    need("leafAge<.25" in author["RING"] and "smoothstep(.065,.25,leafAge)" in author["RING"],"duration")
    probes={}
    for raw in re.findall(r"ZEPHYR_LEAF_RING (.+)",text):
        p=dict(s.split("=",1) for s in raw.split())
        tick=int(p["tick"])
        need(active and tick not in probes and p["applied"]=="1" and
             0<=int(p["slot"])<24 and .05<=float(p["length"])<=.13,"bad pulse")
        probes[tick]=p
    departures={}
    for line in re.findall(r"ZEPHYR_FALL (.+)",text):
        p=dict(s.split("=",1) for s in line.split())
        tick=int(p["tick"])
        key=(p["slot"],p["parent"])
        xy=vector(p["xyz"],3)[:2]
        if p["prior"]=="0" and p["fold"]=="1":
            need(p["creek"]=="1" and p["phase"]=="2","wrong support")
            velocity=vector(p["velocity"],2)
            departures[key,tick]=(xy,velocity,[])
            if tick in probes and probes[tick]["slot"]==p["slot"]:
                pulse=probes.pop(tick)
                # The fixed downstream route uses an unrotated island at the origin.
                need(pulse["parent"]==p["parent"] and math.dist(vector(pulse["world_m"],2),xy)<.0001 and
                     math.dist(vector(pulse["velocity"],2),velocity)<.00002,"wrong motion")
        if p["phase"]=="2":
            for start in range(tick-8,tick):
                item=departures.get((key,start))
                if item:
                    point,speed,errors=item
                    expected=[x+u*(tick-start)/24 for x,u in zip(point,speed)]
                    errors.append(math.dist(expected,xy))
    need(not probes and departures,"unmatched or absent pulses")
    filmed=departures[(str(film["slot"]),str(film["parent"])),film["contact"]]
    need(len(filmed[2])==8,"incomplete contact")
    if active:
        need(f'ZEPHYR_LEAF_RING tick={film["contact"]} parent={film["parent"]} slot={film["slot"]} ' in text,"missing filmed pulse")
    # At 24 Hz the sixth tick is already dark. Retain the eight-tick
    # extrapolation for comparison with the original .36 second choice.
    print("first five ticks max mm",round(1000*max(e for _,_,d in departures.values() for e in d[:5]),3),
          "filmed",round(1000*max(filmed[2][:5]),3))
    print("arrivals",len(departures),"complete",sum(len(d)==8 for _,_,d in departures.values()),
          "filmed peak mm",round(1000*max(filmed[2]),3),"all peak mm",
          round(1000*max(error for _,_,d in departures.values() for error in d),3))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("--active",action="store_true")
    args=parser.parse_args()
    check_graph()
    check(args.log.read_text("utf8"),args.active)
