"""Joint, frame-matched hillside maple comparison. All eight captures must agree."""
import argparse
import json
from pathlib import Path
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CanopyDepth as cd
import CrownGaps


def matrix(pairs):
    if len(pairs)!=4:
        raise ValueError("original, SugarLift, Shoulder and joint pairs required")
    gates=list(cd.review(pairs,wind=True))
    accepted={r["f"] for r in gates if "rejected" not in r}
    arms=[(0,1,"sugar"),(0,2,"shoulder"),(0,3,"joint"),(1,3,"shoulderAfterSugar")]
    stats={}
    for i,j,label in arms:
        selected=[tuple({f:v for f,v in run.items() if f in accepted} for run in pairs[x]) for x in (i,j)]
        if accepted:
            stats[label]={r["f"]:r for r in CrownGaps.review(selected,True)}
    for gate in gates:
        f=gate["f"]
        if f not in accepted:
            yield gate
            continue
        valid={k:v[f] for k,v in stats.items()}
        if any("rejected" in v or v["mode"]!="zenith25" for v in valid.values()):
            raise ValueError("invalid joint comparison")
        result={k:gate[k] for k in ("f","station","hemMatched","hemGust")}
        result["original"]=100*gate["stock"]["main"]["adult"]
        for label,r in valid.items():
            result[label]=dict(cover=100*r["trial"]["main"]["adult"],net=r["net"],
                               closed=r["closed"][1],opened=r["opened"][1],
                               interior=r["65"]["hitByTrial"][0],largest=r["largestSkyPct"][1])
        result["interaction"]=round(result["joint"]["net"]-result["shoulder"]["net"]-result["sugar"]["net"],6)
        yield result


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("logs",type=Path,nargs=8,help="Four visible/hidden pairs in original, SugarLift, Shoulder, joint order")
    args=cli.parse_args()
    pairs=[tuple(cd.crossing(file,visible,model,True) for file,visible in zip(args.logs[i*2:i*2+2],(True,False)))
           for i,model in enumerate((0,3,5,6))]
    rows=list(matrix(pairs))
    for r in rows:
        print(json.dumps(r,allow_nan=False))
    if any("rejected" in r for r in rows):
        raise SystemExit(2)
