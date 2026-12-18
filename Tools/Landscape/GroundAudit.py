"""Check the ordinary Windward layer in one fresh game log or a matched stock pair.

Physical visibility and unchanged stock counts are necessary but cannot
establish equality of gameplay contacts. The mixed-canopy 7/16 gate is separate.
"""
import argparse
import re
from pathlib import Path

KINDS="Fern Sorrel Fungi Moss Litter Deadfall Bilberry Sapling Yarrow Fireweed Oat Fescue Sedge Reed Lyme Shale Wrack Scarp Crook Splitwood Brushwood SlateFans Washstones QuartzChips".split()
LAYER=re.compile(r"LANDSCAPE layer mixed=0 stock_visible=1 physical=1 trunks=(\d+) reef=0 bodies=0\b")
FIRST="Fescue Sorrel Yarrow Fireweed Oat Fern Litter Bilberry".split()
EARLY=re.compile(r"LANDSCAPE early kind=(\w+) count=(\d+) register_ms=(\d+\.?\d*) elapsed_ms=(\d+\.?\d*)")
BATCH=re.compile(r"LANDSCAPE batch=(\w+) instances=(\d+) bytes=(\d+) register_ms=([\d.]+)")
READY=re.compile(r"LANDSCAPE ready trees=(\d+) total=(\d+) groups=(\d+) fog=(\d+) ")
WORLD=re.compile(r"GENESIS_ISLAND digest=([a-f0-9]+) vertices=(\d+) ")
TREES=re.compile(r"GENESIS_GROVE SM_FirNanite count=(\d+) ")
PERCH=re.compile(r"WILDS_PERCH rocks=(\d+) decorativeBatches=\d+ trunks=(\d+)")


def require(ok,why):
    if not ok:
        raise ValueError(why)


def planting(log):
    require(log.count("LANDSCAPE layer ")==1 and len(LAYER.findall(log))==1,
            "expected one visible original forest with query collision and no offshore layer")
    for problem in ("LANDSCAPE swap","LANDSCAPE reef=","LANDSCAPE stock fallback","LANDSCAPE missing",
                    "LANDSCAPE walk appearance late","LANDSCAPE pending mesh=Pine"):
        require(problem not in log,problem)
    ready=READY.findall(log)
    require(len(ready)==1,"expected one complete ground layer")
    n,total,groups,fog=map(int,ready[0])
    require(n==int(LAYER.search(log)[1]) and n>0,"changed physical trees")
    data=BATCH.findall(log)
    kinds={r[0] for r in data}
    require(log.count("LANDSCAPE batch=")==len(data)==groups==len(kinds) and
            kinds<=set(KINDS),"unknown, duplicate or unlogged group")
    require({"Fescue","Sorrel","Fern","Yarrow","Fireweed","Reed","Sedge","Lyme","Shale","Wrack","Scarp"}<=kinds,
            "missing Windward meadow, understory, bank, shore or outcrop")
    if "LANDSCAPE beach variants=6" in log:
        require(set(KINDS[-6:])<=kinds,"incomplete native shore forms")
    require(all(0<int(r[1])<=8192 and int(r[2])>0 for r in data) and
            sum(int(r[1]) for r in data)==total,"instance counts")
    require(log.count("LANDSCAPE reach drop_m=")==fog and 1<=fog<=6,"missing or duplicate mist")
    return n,total,groups,fog


def world(log):
    for phrase in ("Fatal error:", "Ensure condition failed", "GENESIS_REVIEW YIELD", ": Error:"):
        require(phrase not in log,phrase)
    require("LogExit: Exiting." in log,"incomplete exit")
    worlds=WORLD.findall(log)
    trees=TREES.findall(log)
    require(worlds==[("84a44bd3","66049")] and trees==["7666"],"not one reference Windward run")
    perches=PERCH.findall(log)
    require(all(r==("3000","7666") for r in perches),"wildlife surveyed different physical instances")
    return worlds,trees,perches


def opening(log):
    """Validate the prefix against the final unique batches, never add it twice."""
    rows=list(EARLY.finditer(log))
    require(log.count("LANDSCAPE early ")==len(rows)==len(FIRST) and
            [r[1] for r in rows]==FIRST,"missing, malformed or reordered opening")
    batches=list(BATCH.finditer(log))
    totals={r[1]:int(r[2]) for r in batches}
    require(batches and rows[-1].end()<=batches[0].start() and
            batches[-1].end()<=log.find("LANDSCAPE ready "),"late first ground or premature completion")
    times=[float(r[4]) for r in rows]
    require(times==sorted(times),"non-monotonic opening clock")
    require(all(0<int(r[2])<=totals.get(r[1],0) for r in rows),"lost opening instances")
    print("Opening",sum(int(r[2]) for r in rows),"instances in",len(rows),"batches",
          "first/last submission elapsed ms",times[0],times[-1])


def check(active,stock=None,*,arrival=False):
    receipt=world(active)
    n,total,groups,fog=planting(active)
    if arrival: opening(active)
    require(n==int(receipt[1][0]),"different stock count")
    if stock is not None:
        require(receipt==world(stock),"different terrain, trees or wildlife survey")
        require("LANDSCAPE " not in stock,"stock arm contains Landscape events")
    print("Ground-only layer",total,"decorative instances,",groups,"mesh batches,",fog,"local mist volumes")
    print("Original visible query trees",n,"wildlife survey",("present" if receipt[2] else "NOT RUN"))
    print("Coverage check only. Confirm actual pictures, contacts and timing separately.")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("active",type=Path)
    parser.add_argument("--stock",type=Path)
    parser.add_argument("--arrival",action="store_true",help="require the eight early Windward submissions")
    args=parser.parse_args()
    def load(path):
        return path.read_text(encoding="utf-8-sig",errors="replace")
    check(load(args.active),load(args.stock) if args.stock else None,arrival=args.arrival)
