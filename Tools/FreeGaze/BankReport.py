"""Require the same avatar, camera and world across on/off bank passes."""
import argparse
import json
import math
from pathlib import Path
import re


def inspect(text,hold,variant,enabled):
    n=196 if hold else 148
    images=144 if hold else 96
    if text.count("Log file closed,")!=1 or re.search(
            r"LogPython: Error:|GAZE_BANK (FAIL|DEFER)|Ensure condition failed|Fatal error",text):
        raise ValueError("Invalid close or interrupted walk")
    if set(re.findall(r"GENESIS_ISLAND digest=([a-f0-9]+)",text))!={"84a44bd3"}:
        raise ValueError("Wrong world")
    final=f"GAZE_BANK PASS hold={int(hold)} variant={int(variant)} frame={n-1} shots={images}"
    if text.count(final)!=1 or text.count("GAZE_BANK ")!=1:
        raise ValueError("Wrong crossing")
    flags,=re.findall(r'LogInit: Command Line: (.+)',text)
    options=set(flags.split())
    if not {"-GazeBank","-GazeFilm","-FreeGaze","-fps=24","-Deterministic","-benchmark"}<=options:
        raise ValueError("Wrong run controls")
    for name,expected in (("-GazeFirTest",variant),("-GazeReadFir",variant),
                          ("-GazeSightline",enabled),("-GazeBankHold",hold)):
        if (name in options)!=expected:
            raise ValueError("Variant mismatch")
    if variant:
        if text.count(f"GAZE_SIGHT bound enabled={int(enabled)} wind=island")!=1:
            raise ValueError("Wind connection missing")
        count,error=re.findall(r"GAZE_SIGHT restored active=(\d+) maxError=([0-9.]+)",text)[0]
        if int(count)!=(n if enabled else 0) or not 0.<=float(error)<.02:
            raise ValueError("Stale or unverified sightline")
    elif "GAZE_SIGHT " in text:
        raise ValueError("Unexpected material")
    films=re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: (\d+ x \d+)',text)
    if len(films)!=images or len({size for _,size in films})!=1:
        raise ValueError("Incomplete film")
    start=int(films[0][0])
    if [int(k) for k,_ in films]!=list(range(start,start+images)):
        raise ValueError("Discontinuous screenshots")
    data=re.findall(r'GAZE_BANK_POSE (\d+) (.+)',text)
    if [int(i) for i,_ in data]!=list(range(n)):
        raise ValueError("Missing samples")
    poses=[list(map(float,row.split())) for _,row in data]
    if any(len(p)!=11 or not all(map(math.isfinite,p)) or abs(p[9])>.01 or abs(p[10]-90)>.01 for p in poses):
        raise ValueError("Missing pose or lens")
    if math.hypot(*poses[0][:2])>1. or abs(poses[-1][0]+584.327)>2.:
        raise ValueError("Wrong approach")
    if hold:
        if abs(poses[-1][1]+1309.293)>65 or max(p[8] for p in poses)<100 or min(p[8] for p in poses)>-100:
            raise ValueError("Missing reversal")
    elif math.dist(poses[-1][:3],[-584.327,-1697.608,968.995])>3.:
        raise ValueError("Missed the ford")
    return poses,start,films[0][1]


def compare(original,disabled,enabled,hold=False):
    base,start,size=inspect(original,hold,False,False)
    starts=[start]
    errors=[]
    for text,on in ((disabled,False),(enabled,True)):
        poses,first,resolution=inspect(text,hold,True,on)
        if size!=resolution or any(abs(first-s)<(144 if hold else 96) for s in starts):
            raise ValueError("Different frame size or duplicate footage")
        starts.append(first)
        delta=max(abs(i-j) for p,q in zip(base,poses) for i,j in zip(p,q))
        if delta>.001:
            raise ValueError("Changed body or camera path")
        errors.append(delta)
    i=min(range(87,106),key=lambda j:math.hypot(base[j][0]+584.327,base[j][1]+1309.293))
    return dict(frames=len(base),maximum_error=errors,near=[s+i-48 for s in starts],position=base[i][:3],
                resolution=size,visual_review="required")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs",type=Path,nargs=3)
    parser.add_argument("--hold",action="store_true")
    args=parser.parse_args()
    print(json.dumps(compare(*(p.read_text(encoding="utf8",errors="replace") for p in args.logs),hold=args.hold)))
