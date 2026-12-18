"""Compare actual editor instance arrays across visits to the same recipe.

CRC is only a repeatability check on this platform and exact native build.
It is neither a persistent key nor a proof of peer or collision equivalence.
"""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
from Compare import read, require, WARMUP
from GroundAudit import planting

GROUP = re.compile(r"LANDSCAPE transforms=(\w+) count=(\d+) crc=([a-f0-9]{8}) pso=(\d+)")
BATCH = re.compile(r"LANDSCAPE batch=(\w+) instances=(\d+) bytes=(\d+) register_ms=([\d.]+)")
GROVE = re.compile(r"GENESIS_GROVE SM_FirNanite count=(\d+) ")
TREE = {"Fir","Pine","Birch","Snag","Alder"}


def inventory(body,ground=False):
    groups=GROUP.findall(body)
    batches=BATCH.findall(body)
    initial=GROVE.findall(body)
    require(len(initial)==1 and len(batches)==len(groups)>0, "one complete grove required")
    values={kind:(int(n),crc) for kind,n,crc,pso in groups if pso=="0" and int(n)>0}
    require(len(groups)==len(values),"missing, duplicate or pending group")
    require({name:int(n) for name,n,_,_ in batches}=={k:v[0] for k,v in values.items()},
            "registration and realization disagree")
    if ground:
        require(not TREE.intersection(values) and planting(body)[0]==int(initial[0]),
                "unexpected tree replacement")
    else:
        require(sum(v[0] for k,v in values.items() if k in TREE)==int(initial[0]),"changed trunk count")
    print(len(values),"batches,",sum(v[0] for v in values.values()),"instances,",
          sum(int(row[2]) for row in batches),"retained CPU transform bytes")
    return values


def check(args):
    first=None
    for log in args.logs:
        body=log.read_text(encoding="utf-8-sig",errors="replace")
        rows=read(log,1,"-LandscapeFilm" in body,"-LandscapeValley" in body,ground=args.ground)
        values=inventory(body,args.ground)
        signature=(rows[WARMUP][1],values)
        if first is not None:
            require(signature==first,"different placement or terrain")
        else:
            first=signature
    if len(args.logs)>1:
        require(len({p.resolve() for p in args.logs})==len(args.logs),"repeat path")
        print("Same terrain digest, counts and matrix CRCs over",len(args.logs),"logs")


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--ground",action="store_true")
    ap.add_argument("logs",type=Path,nargs="+")
    check(ap.parse_args())
