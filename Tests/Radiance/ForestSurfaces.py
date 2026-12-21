"""Screen-aligned surface diagnostics. Patches include moving and overlapping objects."""
from pathlib import Path
import argparse
import re
from statistics import median
import numpy as np
from PIL import Image
from ForestRead import fields
from ReadShelter import capture,matched,SHOTS


# Aligned to the 64 x 36 pre-post-processing point grid at 1600 x 900.
BOXES={"trunk":(375,50,525,500),"grass":(1025,475,1475,800),"gap":(1125,50,1575,350),
       "shrub":(850,375,1125,600),"trail":(500,525,1025,825)}


def describe(root,key):
    name="Height179"+key
    signature,frames,views,_=capture(root,name)
    log=(root/"Evidence"/(name+".log")).read_text(encoding="utf8",errors="replace")
    grid={int(s["source"]):s for s in fields(log,"WOOD_SAMPLE")}
    data={}
    for i in [8,10,24]:
        frame=SHOTS[i]
        rows=[grid[f] for f in grid if frame-24<f<=frame]
        data[i]={"gain":views[frame][0],"scene":views[frame][1]}
        if rows:
            data[i]["samples"]=len(rows)
            data[i]["pre"]=median(s["pre"] for s in rows)
            for p in ("trunk50","trunk90","grass50","grass90","gap90"):
                data[i][p]=median(s[p] for s in rows)
        path=root/"Tests"/("BookRoute-"+name)/"Saved/Screenshots/WindowsEditor"/f"ScreenShot{i:05d}.png"
        with Image.open(path) as src:
            for area,rect in BOXES.items():
                roi=np.asarray(src.crop(rect).convert("L"))
                data[i][area]=dict(mean=round(float(roi.mean()),2),
                    p90=int(np.percentile(roi,90)),black=round(float(np.mean(roi<10)),4),
                    bright=round(float(np.mean(roi>=150)),4),clipped=round(float(np.mean(roi==255)),5))
    return signature,data


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("root",type=Path)
    parser.add_argument("extra",nargs="*")
    args=parser.parse_args()
    master=None
    rows={}
    for key in "Cache GIA Eye2 Eye3 Eye4 Soft Dusk GIC Together".split()+args.extra:
        assert re.fullmatch("[A-Za-z0-9]+",key)
        signature,rows[key]=describe(args.root,key)
        if master is None:
            master=signature
        assert matched(master,signature),key
    for i in [8,10,24]:
        print("Shot",i,"gain scene trunk grass gap shrub trail gap150% trail<10% trunk50 grass90 gap90")
        for key,row in rows.items():
            r=row[i]
            print(key,round(r["gain"],2),r["scene"],*(r[q]["mean"] for q in BOXES),
                  round(100*r["gap"]["bright"],2),round(100*r["trail"]["black"],2),
                  *(r.get(s,"-") for s in ("trunk50","grass90","gap90")))
