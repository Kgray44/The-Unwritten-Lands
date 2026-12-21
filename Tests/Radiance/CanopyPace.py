"""Compare identical camera traversals at fixed 24 Hz without screenshots or readback."""
import argparse
import csv
import json
import math
import re
from pathlib import Path

import numpy as np
import ForestLight as route

METRICS=("GPUTime","FrameTime","GameThreadTime","RenderThreadTime","RHIThreadTime",
         "RHI/DrawCalls","RHI/PrimitivesDrawn","DrawCall/ShadowDepths","MemoryFreeMB")


def recorded(key,original):
    if not re.fullmatch(r"ForestLight[0-9]+[A-Za-z0-9]+",key):
        raise ValueError(key)
    text=(route.Package.LOG/(key+".log")).read_text(errors="replace")
    route.check_crossing(text,"A",False,False,0)
    if ("-OriginalVault" in text)!=original or any(k not in text for k in (
            "-CanopyPace","LogExit: Exiting","RAD_STOP pending=0","WOODLAND_SEATS total=8922 missing=0")):
        raise ValueError("configuration")
    if any(k in text for k in ("-ZephyrOff","RAD_CANOPY f=","RAD_SITE f=","Tracing Screenshot",
                                "Ensure condition failed",": Error:","Fatal error")):
        raise ValueError("unexpected instrumentation or errors")
    markers=re.findall(r"O11_CANOPY seed=204 version=2 key=(\d+) code=(.+)",text)
    groups=dict(markers)
    expected="Bankwood" if original else "Palmate"
    if len(markers)!=22 or len(groups)!=22 or not groups["11202"].startswith(
            f"202 mesh=SM_{expected}_Vault parent=M_SunleafMaple n=955 read=955 pose=a419bd53 same=1 "):
        raise ValueError("tree registration")
    groups["11202"]=groups["11202"].replace(expected,"VaultForm").split(" geometry=")[0]
    views=re.findall(r"\[( *\d+)\]LogTemp: Display: ((?:V15_VIEW|DEEP_VIEW|V15_END) .+)",text)
    if len(views)!=26:
        raise ValueError("missing views")
    end=1000+int(views[-1][0])
    if not 1750<end<1900:
        raise ValueError("incorrect walk length")
    cams=[(int(f),line) for f,line in re.findall(r"RAD_CRYSTAL f=(\d+) (.+)",text) if 1100<=int(f)<end]
    if sorted(f for f,_ in cams)!=list(range(1100,end)):
        raise ValueError("camera gap")
    folder=route.Package.ROOT/"Tests"/("BookRoute-"+key)/"Saved/Profiling/CSV"
    file,=folder.glob("*.csv")
    with file.open(newline="",encoding="utf-8-sig") as fh:
        reader=csv.reader(fh)
        header=next(reader)
        indices=[header.index(k) for k in METRICS]
        rows=[]
        starts=[]
        for frame,row in enumerate(reader,1):
            if "Genesis.BookRoute V15CanopyA" in row[0]:
                starts.append(frame)
            if 1100<=frame<end:
                rows.append([float(row[i]) for i in indices])
    sample=np.asarray(rows)
    if (starts!=[1090] or len(rows)!=end-1100 or not np.isfinite(sample).all()
            or np.any(sample[:,:4]<=0) or np.any(sample[:,5:7]<=0) or np.any(sample[:,7]<0) or not np.any(sample[:,7]>0)
            or np.any(sample[:,8]<=0)):
        raise ValueError("missing or invalid performance data")
    return (groups,views,sorted(cams)),sample


def compare(old,new):
    if old[0]!=new[0] or old[1].shape!=new[1].shape:
        raise ValueError("display, camera, traversal or window changed")
    def summary(a):
        return [round(float(x),3) for x in np.percentile(a,[50,95,99],method="inverted_cdf")]
    return dict(frames=len(old[1]),percentiles=[50,95,99],metrics={
        key:dict(original=summary(a),palmate=summary(b))
        for key,a,b in zip(METRICS,old[1].T,new[1].T,strict=True)})


def matched(runs):
    """Diagnostic only. Never substitute or interpolate frames from another visit."""
    if len(runs) not in (2,4):
        raise ValueError("expected one pair or two pairs in reverse order")
    (groups,views,base),sample=runs[0]
    for (g,v,c),a in runs:
        if (g!=groups or v!=views or len(c)!=len(base) or a.shape!=sample.shape or len(c)!=len(a)
                or any(u[0]!=w[0] for u,w in zip(c,base,strict=True))):
            raise ValueError("display, traversal or timeline changed")
    keep=np.array([all(item[0][2][i]==camera for item in runs) for i,camera in enumerate(base)])
    if not np.any(keep):
        raise ValueError("no exact submitted views")
    dropped=[camera[0] for camera,ok in zip(base,keep) if not ok]
    def subset(i):
        return (groups,views),runs[i][1][keep]
    result=dict(excluded=dropped,scheduled=len(base),first=compare(subset(0),subset(1)))
    if len(runs)==4:
        result["reverse"]=compare(subset(3),subset(2))
        a,b,c,d=[subset(i)[1] for i in range(4)]
        # The mean of the two per-frame contrasts cancels linear drift when
        # runs are equally spaced. Report both orders even when they disagree.
        change=((b-a)+(c-d))*.5
        result["medianPairedChange"]={k:round(float(np.median(x)),4)
                                      for k,x in zip(METRICS,change.T,strict=True)}
    return result


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("original")
    ap.add_argument("field")
    ap.add_argument("--matched",action="store_true",help="Report exact matched frames and exit 2 for any exclusions")
    ap.add_argument("--reverse",nargs=2,metavar=("FIELD","ORIGINAL"))
    args=ap.parse_args()
    keys=[args.original,args.field,*(args.reverse or [])]
    if len(set(keys))!=len(keys):
        ap.error("independent recordings required")
    logs=[route.Package.LOG/(k+".log") for k in keys]
    if args.reverse and any(p.stat().st_mtime_ns>=q.stat().st_mtime_ns for p,q in zip(logs,logs[1:])):
        ap.error("expected original, field, field, original in capture order")
    runs=[recorded(key,i in (0,3)) for i,key in enumerate(keys)]
    result=matched(runs) if args.matched or args.reverse else compare(*runs)
    print(json.dumps(result,indent=2))
    if result.get("excluded"):
        raise SystemExit(2)
