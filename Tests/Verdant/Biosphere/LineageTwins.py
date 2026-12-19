"""Exact and local-neighbour comparisons. No camera or runtime state."""
import csv
from collections import Counter
import math
from pathlib import Path
import sys


def rows(path):
    with path.open(newline="") as src:
        out={(float(q["X"]),float(q["Y"])):int(q["Form"]) for q in csv.DictReader(src)}
    return out


def compare(label,region,w,r):
    left={xy:f for xy,f in w.items() if region(*xy)}
    right={xy:f for xy,f in r.items() if region(*xy)}
    common=left.keys()&right.keys()
    # Merely moving a trunk by a few centimetres does not break visual twins.
    bins={}
    for x,y in right:
        bins.setdefault((math.floor(x),math.floor(y)),[]).append((x,y))
    close=close_form=0
    for (x,y),f in left.items():
        u,v=math.floor(x),math.floor(y)
        near=[right[q] for i in range(u-1,u+2) for j in range(v-1,v+2)
              for q in bins.get((i,j),()) if math.hypot(x-q[0],y-q[1])<=1.]
        close+=bool(near)
        close_form+=f in near
    print(label,"Wildwood",len(left),"Ridge",len(right),"identical",len(common),
          sum(left[p]==right[p] for p in common),"within1m",close,close_form,
          "species",dict(sorted(Counter(right.values()).items())))
    if label.startswith("fresh"):
        assert not common


def report(control,new=None):
    tests={"island":lambda x,y:True,"walk":lambda x,y:0.<=x<144. and abs(y)<48.,
           "flank":lambda x,y:1.<=x<63. and -39.<=y< -10.}
    for layer in ("","Late","Nurse","Lower","Recruits"):
        path=control/("WildwoodMixed"+layer+".csv")
        if not path.is_file():
            continue
        w=rows(path)
        r=rows(control/("RidgeMixed"+layer+".csv"))
        for name,region in tests.items():
            compare(f"baseline {layer or 'canopy'} {name}",region,w,r)
            if not layer and new:
                compare("fresh canopy "+name,region,w,rows(new))


if __name__=="__main__":
    report(*(Path(p) for p in sys.argv[1:]))
