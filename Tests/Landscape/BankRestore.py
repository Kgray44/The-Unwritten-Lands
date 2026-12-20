"""Read a bank-edition mark again in a second private 24 Hz process.
Use the same BankReturn trial profile with WayfinderSkipFront. Omit
WoodlandBankStand to test restoration from the mark alone. Keep GPU and
grounded witnesses on. Print CSV for 1360 frames or check FIRST LOAD.
"""
import argparse
from pathlib import Path
import re
from BankReturn import read, need


def receipt(first, load):
    _, run = read(first, True)
    world = run["world"]
    need("Log file closed," in load and not re.search(
        r"Fatal error|: Error:|Ensure condition failed|BANK_FRAME rejected|LL_STRATA invalid|REGION_REJECT",load),
        "unclean restore")
    need("-WayfinderSkipFront" in load and "-WoodlandBankStand" not in load, "creation override")
    visits = r"VALLEY_RETURN action=(\w+) version=(\d+) id=(\w+) digest=(\w+) x=([-\d.]+) y=([-\d.]+)"
    a,b = (re.findall(visits,s) for s in (first,load))
    need(len(a)==3 and [v[0] for v in a]==["saved","visited","saved"] and
         all(v[1:4]==("8",world,"845b1ddb") for v in a) and a[0][1:]==a[1][1:] and
         a[1][4:]!=a[2][4:] and b==[("visited",*a[2][1:])], "mark changed")
    def rows(s,key):
        return [dict(x.split("=",1) for x in raw.split() if "=" in x)
                for raw in re.findall("LogTemp: Display: "+key+" (.+)",s)]
    for key in ("WOODLAND_LANDED","WOODLAND_INPUT"):
        row, = rows(load,key)
        need(row["id"]==world and row["restore"]=="1", "wrong visit")
    for key,fields in [("WILDWOOD_FOREST","digest trees bodies ids"),("WILDWOOD_CANOPY","parents snapshot"),
                       ("WOODLAND_SEATS","total missing"),("WOODLAND_BANK","complete alder willow ids")]:
        left, = rows(first,key)
        right, = rows(load,key)
        need(all(left[f]==right[f] for f in fields.split()), key)
    need(rows(first,"WOODLAND_RIVER_SITE")==rows(load,"WOODLAND_RIVER_SITE"), "new bank poses")
    gpu, = rows(load,"BANK_GPU")
    need(gpu["world"]==world and gpu["snapshot"]==run["gpu"][0]["snapshot"] and
         gpu["requested"]==gpu["received"]==gpu["verified"]=="108" and gpu["current"]=="1" and
         0<=float(gpu["max_pivot_mm"])<=.25, "missing restored poses")
    feet = rows(load,"LL_STRATA")
    need(len(feet)>=2 and all(f["world"]==world and f["stamp"]==gpu["snapshot"] and
         f["edition"]=="1" for f in feet), "restored walk")
    return world,a[-1][4:],gpu


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--check",type=Path,nargs=2)
    args=p.parse_args()
    if args.check:
        print(receipt(*(path.read_text(encoding="utf-8-sig",errors="replace") for path in args.check)))
    else:
        print("450:Shot,465:Input.+key L,466:Input.-key L,1190:Shot,1200:Genesis.BookRoute Creekward,"
              "1214:Input.+key W,1250:Input.-key W,1280:Genesis.BookRoute RidgeEye,1281:Shot")
