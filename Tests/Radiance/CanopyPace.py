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


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("original")
    ap.add_argument("field")
    args=ap.parse_args()
    print(json.dumps(compare(recorded(args.original,True),recorded(args.field,False)),indent=2))
