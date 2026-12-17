"""Check synchronized 24 Hz open-eye samples and estimate visible lid motion.

From the character checkout run with the zero-lift and fitted SmileReel logs.
A change in the lower margin is measured against the upper margin of the
same eye. This is a local image match, not an anatomical measurement.
"""
from pathlib import Path
import argparse
import re

from PIL import Image
import numpy as np


def take(log,control):
    data = log.read_text(encoding="utf-8-sig",errors="replace")
    level = 0. if control else .08
    if (any(p in data for p in (": Error:","EMBODY_FILM FAIL","LogMaterial: Warning:","GENESIS_REVIEW YIELD"))
            or f"EMBODY_FILM PASS smile frames=192 elapsed=8.000 lift={level:.3f}" not in data
            or "Log file closed" not in data):
        raise ValueError("Need a complete SmileReel take")
    args, = re.findall(r"LogInit: Command Line: (.+)",data)
    flags = set(args.lower().split())
    if (("-smilecontrol" in flags)!=control or not
            {"-explorersmile","-explorersable","-explorerash","-benchmark","-fps=24","-smilereel"}<=flags):
        raise ValueError("Wrong take")
    files = re.findall(r'Tracing Screenshot "(ScreenShot(\d+))" taken with size: (\d+) x (\d+)',data)
    cues = re.findall(r"EMBODY_SMILE frame=(\d+) phase=([\d.]+) weight=([\d.]+) squint=([\d.]+) "
                      r"fov=([\d.]+) lift=([\d.]+)",data)
    if len(files)!=192 or len(cues)!=192:
        raise ValueError("Incomplete take")
    names, samples = [],[]
    for j,((name,n,w,h),cue) in enumerate(zip(files,cues)):
        path=Path("Saved/Screenshots/WindowsEditor",name+".png")
        if (int(n)!=int(files[0][1])+j or (int(w),int(h))!=(1014,550) or int(cue[0])!=j
                or float(cue[-1])!=level or float(cue[-2])!=45. or not path.is_file()):
            raise ValueError(f"Mismatched sample {j}")
        names.append(path)
        samples.append(tuple(map(float,cue[1:4])))
    return names,samples


def pixels(path):
    with Image.open(path) as f:
        if f.size!=(1014,550):
            raise ValueError("Changed viewport")
        return np.asarray(f)[145:285,275:675,:3].astype(float)@[.2126,.7152,.0722]


def match(a,b,x,y):
    # Same lens and fixed time. Find the integer vertical offset giving the
    # smallest mean absolute difference over the central eye margin.
    patch=a[y-5:y+6,x-21:x+22]
    if np.std(patch)<5.:
        raise ValueError("No local contrast")
    return min(range(-4,5),key=lambda dy: np.mean(abs(patch-b[y-5+dy:y+6+dy,x-21:x+22])))


def locate(a,x0):
    # The idle pose shifts the whole head sideways by about 50 px.
    # Look for a dark pupil between the iris ring and two light sclerae.
    v,u=np.mgrid[36:89,x0-23:x0+64]
    def avg(x):
        return sum(a[v+j,u+x+i] for i in (-2,0,2) for j in (-1,0,1))/9.
    dark=avg(0)
    iris=np.minimum(avg(-9),avg(9))
    edges=np.minimum(avg(-19),avg(19))
    strength=.6*iris+.4*edges-dark
    ix=np.unravel_index(np.argmax(strength-.6*dark),dark.shape)
    return int(u[ix]),int(v[ix]),dark[ix],strength[ix]


def compare(old,new):
    prior,steps=take(old,True)
    trial,samples=take(new,False)
    if steps!=samples or set(prior)&set(trial):
        raise ValueError("The recorded blink phases or expression controls do not match")
    # The face is neutral through frame 19, including the two initial blinks.
    for label,span in (("rest",range(20)),("smile",range(49,139,2)),("return",range(181,192))):
        values=[]
        for j in span:
            phase,weight,_=samples[j]
            if min(abs(phase-t) for t in (2.17,5.48,5.81,10.93))<.24:
                continue
            if ((label=="rest" and weight!=0.) or (label=="smile" and weight<=.96)
                    or (label=="return" and weight>=.04)):
                raise ValueError(f"Unsettled pose at {j}")
            a,b=pixels(prior[j]),pixels(trial[j])
            row=[]
            for center in (122,261):
                x,y,dark,contrast=locate(a,center)
                if dark>43. or contrast<35.:
                    raise ValueError(f"Check eye position at {j}")
                if center==122:
                    left=(x,y)
                elif not 127<=x-left[0]<=150 or abs(y-left[1])>12:
                    raise ValueError(f"Check pair at {j}")
                row.extend((match(a,b,x,y-9),match(a,b,x,y+9)))
            values.append(row)
        if len(values)<4:
            raise ValueError("Too few matched open-eye frames")
        pair=np.array(values)
        print(label,len(values),"upper, lower shifts in px per eye",np.median(pair,axis=0))
        print("lower minus upper, quartiles",np.percentile(pair[:,1::2]-pair[:,::2],[25,50,75],axis=0))
    print("PASS 192 paired camera, blink, squint and smile samples")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control",type=Path)
    parser.add_argument("trial",type=Path)
    cli=parser.parse_args()
    compare(cli.control,cli.trial)
