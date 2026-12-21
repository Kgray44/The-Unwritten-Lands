"""Compare full-resolution Pines colour alongside depth. No image writes."""
import argparse
import json
import re
from pathlib import Path
import sys

import numpy as np
from PIL import Image

import ForestLight as route
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CanopyDepth as depth

FRAMES = (1133,1305,1463,1623,1784)
DETAIL = {"low":(742,566,949,780), "blade":(1132,155,1209,230)}


def take(key,model=4,ordinal=False):
    if not re.fullmatch(r"ForestLight[0-9]+[A-Za-z0-9]+",key):
        raise ValueError("expected a capture key")
    path=route.Package.LOG/(key+".log")
    text=path.read_text(errors="replace")
    controls=depth.crossing(path,True,model,True,ordinal)
    if tuple(controls)!=FRAMES or any(c["station"]!="A"+str(i) or c.get("drift")!="disabled"
                                      for i,(c,_) in enumerate(controls.values())):
        raise ValueError("Use forward A at 24 Hz with --no-drift")
    traces=re.findall(r'\[ *(\d+)\]LogCore: Display: Tracing Screenshot "ScreenShot(\d+)" taken with size: 1600 x 900',text)
    if [int(n) for _,n in traces]!=list(range(25)):
        raise ValueError("Missing or duplicate walk stills")
    folder=route.Package.ROOT/"Tests"/("BookRoute-"+key)/"Saved/Screenshots/WindowsEditor"
    images={}
    for i,f in enumerate(FRAMES):
        frame,number=traces[5*i+1]
        if int(frame)!=f%1000:
            raise ValueError("Screenshot outside the measured view")
        images[f]=folder/("ScreenShot"+number+".png")
    groups=route.maple_rows(text,ordinal) if model==4 else None
    return groups,controls,images


def pixels(path):
    with Image.open(path) as im:
        if im.format!="PNG" or im.size!=(1600,900) or im.mode not in ("RGB","RGBA"):
            raise ValueError("Require the original 1600 by 900 capture")
        return np.array(im,dtype=np.int16)[:,:,:3]


def difference(base,other):
    delta=other-base
    peak=np.abs(delta).max(axis=2)
    return dict(changed=int(np.count_nonzero(peak)),over8=int(np.count_nonzero(peak>8)),
                meanAbs=round(float(np.abs(delta).mean()),5),peak=int(peak.max()),
                bias=[round(float(v),5) for v in delta.mean(axis=(0,1))])


def compare(keys,geometry):
    if len(set(keys))!=len(keys) or len(keys)!=(2 if geometry else 3):
        raise ValueError("Use distinct captures. Geometry needs Lift, Palm. Phase needs Palm, repeat Palm, ordinal.")
    runs=([take(keys[0],3),take(keys[1])] if geometry else
          [take(k,ordinal=i==2) for i,k in enumerate(keys)])
    if not geometry and any(run[0]!=runs[0][0] for run in runs):
        raise ValueError("Changed geometry or registration")
    for f in FRAMES:
        controls=[run[1][f][0] for run in runs]
        reference=controls[0]
        if any({k:v for k,v in c.items() if k!="gust"} !=
               {k:v for k,v in reference.items() if k!="gust"} for c in controls[1:]):
            raise ValueError(f"Changed camera, crown clocks, weather or station at frame {f}")
        masks=[run[1][f][1] for run in runs]
        images=[pixels(run[2][f]) for run in runs]
        regions={"scene":(0,0,1600,900)}
        if f==1133:
            regions.update(DETAIL)
        rows={}
        for name,(x,y,u,v) in regions.items():
            samples=[a[y:v,x:u] for a in images]
            rows[name]=[difference(samples[0],s) for s in samples[1:]]
        yield dict(frame=f,hemMatched=len({c["gust"] for c in controls})==1,
                   changedMask=[int(np.count_nonzero(m!=masks[0])) for m in masks[1:]],
                   comparisons=keys[1:],reference=keys[0],rgb=rows)


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("keys",nargs="+")
    cli.add_argument("--geometry",action="store_true",help="Check sensitivity with the older Lift and Palm pair")
    args=cli.parse_args()
    for row in compare(args.keys,args.geometry):
        print(json.dumps(row,allow_nan=False))
