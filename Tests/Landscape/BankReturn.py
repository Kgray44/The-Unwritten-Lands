"""Wildwood from the landing to the river and back. Core BookRoute, 24 Hz,
1780 frames, solo Development Editor with VerdantRoam, CoveMenuReview,
LivingWilds, WoodlandSample, WoodlandWalkWitness and WoodlandBankGPU.
Use --menu for the solo Riverbank choice without a generation flag.
Earlier builds required WoodlandBankStand on Wildwood for the trial.
"""
import argparse
import math
import re
import sys
from pathlib import Path


def commands(menu=False):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Wildlife"))
    from ShelterWalk import route
    start, _ = route("Wildwood", 2712963596, "Control").split("1060:Shot,")
    if menu:
        # The three original woodland rows stay in their original order.
        start = start.replace("399:Genesis.BookRoute Frame,",
            "272:Genesis.BookRoute Down,279:Genesis.BookRoute Down,286:Genesis.BookRoute Down,"
            "399:Genesis.BookRoute Frame,")
    # Two forward holds at about 25 and 37 m. No camera detach, teleport,
    # sprint, view correction after a hit, or movement during a screenshot.
    events = {1020:"Shot", 1040:"+key W", 1048:"-key W", 1062:"Creekward",
              1074:"+key V", 1075:"-key V", 1100:"+key W", 1241:"-key W",
              1280:"+key W", 1349:"-key W", 1390:"Across", 1436:"+key W",
              1646:"-key W", 1700:"+key K", 1701:"-key K"}
    for t in (1095, 1152, 1205, 1269, 1310, 1378, 1426, 1498, 1550, 1600, 1678):
        events[t] = "RidgeEye"
        events[t+1] = "Shot"
    def cmd(a):
        if a.startswith(("+","-")):
            return "Input."+a
        return a if a == "Shot" else "Genesis.BookRoute "+a
    return start + ",".join(f"{i}:{cmd(a)}" for i,a in sorted(events.items()))


def need(ok, reason):
    if not ok:
        raise ValueError(reason)


def vector(s, n):
    v = tuple(map(float, s.split(",")))
    need(len(v)==n and all(map(math.isfinite,v)), "invalid vector")
    return v


def read(log, bank):
    need("Log file closed," in log and not re.search(
        r"Fatal error|: Error:|Ensure condition failed|REGION_REJECT|LL_STRATA invalid|BANK_FRAME rejected", log),
        "incomplete or failed visit")
    def rows(tag):
        for raw in re.findall(r"LogTemp: Display: "+tag+r" (.+)", log):
            pairs = [s.split("=",1) for s in raw.split() if "=" in s]
            need(len(pairs)==len(dict(pairs)), "duplicate field")
            yield dict(pairs)
    def one(tag):
        found = list(rows(tag))
        need(len(found)==1, f"expected one {tag}")
        return found[0]
    forest, seats, stand = map(one, ("WILDWOOD_FOREST","WOODLAND_SEATS","WILDWOOD_CANOPY"))
    expected = ("9030","8702","c3ac4f2452d0c2f1") if bank else ("8922","8594","2f28620e5b94821d")
    need((forest["trees"],forest["bodies"],forest["ids"])==expected and forest["digest"]=="845b1ddb"
         and forest["trees"]==seats["total"]==stand["parents"] and seats["missing"]=="0", "stand")
    for tag in ("WOODLAND_NURSERY_READY","WOODLAND_FRINGE_READY","WOODLAND_BANK"):
        need(one(tag)["complete"]=="1", tag)
    world = one("WOODLAND_LANDED")["id"]
    need(re.fullmatch("[A-F0-9]{32}", world) and int(world,16) and one("WOODLAND_INPUT")["id"]==world
         and "VERDANT_ARRIVAL placed=1 fallback=0" in log, "arrival")
    trees = list(rows("WOODLAND_RIVER_SITE"))
    gpu = list(rows("BANK_GPU"))
    if bank:
        need(len(gpu)==1, "missing or repeated GPU readback")
        g, = gpu
        need(g["world"]==world and g["snapshot"]==stand["snapshot"] and g["current"]=="1" and
             g["requested"]==g["received"]==g["verified"]=="108" and
             0<=float(g["max_pivot_mm"])<=.25, "GPU tree frames")
        need(len(trees)==len({q["id"] for q in trees})==108 and
             {"876182765722","876182765724"} <= {q["id"] for q in trees} and
             {q["side"] for q in trees}=={"-1","1"} and
             all(2.5<=float(q["axis_m"])<=15 and 0<=float(q["grade"])<=.52 for q in trees),
             "bank membership")
    else:
        need(not gpu and not trees, "control changed")
    samples = list(rows("LL_STRATA"))
    pos = []
    for i,s in enumerate(samples):
        need(int(s["n"])==i and s["world"]==world and s["stamp"]==stand["snapshot"] and
             s["digest"]==forest["digest"] and s["edition"]==str(int(bank)), "changed walk")
        p = vector(s["xy"]+","+s["z"],3)
        need(not i or math.dist(p,pos[-1])<3.5, "movement discontinuity")
        pos.append(p)
    need(len(pos)>=30 and math.dist(pos[0],pos[-1])<3.5 and math.hypot(*pos[0][:2])<1, "no return")
    edge = min(range(len(pos)),key=lambda i:pos[i][1])
    need(pos[edge][1]<-35 and float(samples[edge]["route_m"])<8, "missed bank")
    eyes = list(rows("RIDGE_EYE"))
    need(len(eyes)==11 and all(e["detached"]=="0" for e in eyes), "missing character eyes")
    views = [vector(e["xyz"],3) + vector(e["direction"],2) + (float(e["fov"]),) +
             vector(e["sun"],3) + (float(e["rain"]),float(e["cloud"])) for e in eyes]
    need(-2750<views[3][1]<-2250 and -4000<views[5][1]<-3500 and
         all(abs(v[4]-(-90 if i<6 else 90))<.5 for i,v in enumerate(views)), "sightline")
    need("GENESIS_NOTICE Waymark saved" in log.split("RIDGE_EYE ")[-1], "missing save after return")
    near = samples[max(0,edge-6):edge+7]
    return views,dict(world=world, stations=len(pos), near_y=pos[edge][1],
                       shade=round(sum(float(r["shade"]) for r in near)/len(near),4),
                       young=int(one("WOODLAND_BANK")["alder"])+int(one("WOODLAND_BANK")["willow"]),
                       adults=len(trees), gpu=gpu)


def compare(control, trial, menu=False):
    if menu:
        need("-WoodlandBankStand" not in trial and "Wildwood Riverbank arrival saved" in trial
             and "GENESIS_NOTICE Wildwood Riverbank" in trial, "missing new menu route")
    a, left = read(control, False)
    b, right = read(trial, True)
    need(left["world"]!=right["world"], "reuse")
    for i,(p,q) in enumerate(zip(a,b,strict=True)):
        need(math.dist(p[:3],q[:3])<=3 and p[3:]==q[3:], f"unmatched eye or weather {i}")
    return left,right


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check",nargs=2,type=Path,metavar=("CONTROL","TRIAL"))
    parser.add_argument("--menu", action="store_true")
    args=parser.parse_args()
    if args.check:
        print(compare(*(p.read_text(encoding="utf-8-sig",errors="replace") for p in args.check), menu=args.menu))
    else:
        print(commands(args.menu))
