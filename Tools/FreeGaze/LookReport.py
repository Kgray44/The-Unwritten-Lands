"""Measure vertical screen movement between the two filmed Windward sprints."""
import argparse
from pathlib import Path
import statistics
import numpy as np
from PIL import Image
from ObservationReport import frames
from StepReport import check_route
from FeelReport import observed


def landmark_shifts(a,b):
    # At fixed control yaw these five strips cover the top half of the
    # scene. Reject flat sky, large changes and ambiguous matches. This
    # checks the rendered view, without inferring comfort or world scale.
    results=[]
    for x in (160,330,500,670,840):
        a0=a[56:240:2,x-60:x+60:2]
        if a0.std()<15.:
            continue
        patch=a0-a0.mean()
        scores=[]
        for offset in range(-24,25):
            b0=b[56+offset:240+offset:2,x-60:x+60:2]
            if b0.std()<10.:
                scores.append(-1.)
                continue
            scores.append(float((patch*(b0-b0.mean())).mean()/(a0.std()*b0.std())))
        index=int(np.argmax(scores))
        if (0<index<len(scores)-1 and scores[index]>.88 and
                max(score for j,score in enumerate(scores) if abs(j-index)>3)<scores[index]-.025):
            results.append(index-24)
    return results


def check(earlier,later,directory):
    first,second=[p.read_text(encoding="utf-8",errors="replace") for p in (earlier,later)]
    scene,old,angles,_=observed(first,"full")
    world,new,control,_=observed(second,"full")
    if (scene!=world or angles!=control or any(check_route(rows)[2]!=472 for rows in (old,new)) or
            any(abs(a[i]-b[i])>.001 for a,b in zip(old,new) for i in (*range(7),8,9,10,14,16,17,18))):
        raise ValueError("Different motion or view controls")
    x0,x1=frames(first)
    y0,_=frames(second)
    if x1>=y0:
        raise ValueError("Recordings overlap")
    def read(start,i):
        with Image.open(directory/f"ScreenShot{start+i-120:05d}.png") as img:
            if img.size!=(1014,550):
                raise ValueError("Wrong image dimensions")
            return np.asarray(img.convert("L"),dtype=np.float32)
    for label,steps in (("walk",range(185,221,5)),("sprint",range(365,401,5)),
                        ("air",range(425,461,5)),("recovery",range(510,546,5))):
        values=[]
        for i in steps:
            shifts=landmark_shifts(read(x0,i),read(y0,i))
            if len(shifts)>=3:
                values.append(statistics.median(shifts))
        if len(values)<6:
            raise ValueError(f"Too few landmark matches during {label}")
        print(label,len(values),"pairs, vertical shift in pixels",values,"median",statistics.median(values))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ("earlier","later","directory"):
        parser.add_argument(key,type=Path)
    args=parser.parse_args()
    check(args.earlier,args.later,args.directory)
