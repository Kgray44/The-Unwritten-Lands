"""Check the sustained sprint on the filmed Windward walk, including the release."""
import json
import re
from pathlib import Path
import sys
from FeelReport import observed
from ObservationReport import frames
from StepReport import check_route


def check_lean(before,after):
    base,old,angles,_=observed(before,"full")
    scene,new,control,_=observed(after,"full")
    if base!=scene or angles!=control or not all(t.count("GAZE_STRIDE v8 profile=full")==1
            and "-GazeFilm" in t for t in (before,after)):
        raise ValueError("Need the same full strength route")
    prior,latest=frames(before),frames(after)
    if prior[1]>=latest[0]:
        raise ValueError("Unordered recordings")
    for rows in (old,new):
        if check_route(rows)[2]!=472:
            raise ValueError("Different touchdown")
    error=max(abs(r[i]-b[i]) for b,r in zip(old,new) for i in (*range(7),8,9,10,12,14,16,17,18))
    if error>.001:
        raise ValueError(f"Changed path, sway, inputs, pose or lens {error}")
    if "-GazeCheckStop" not in after:
        raise ValueError("Missing near-plane review")
    corners=[(int(i),float(r),float(x),float(edge)) for i,r,x,edge in re.findall(
        r"GAZE_STOP sample=(\d+) radius=([\d.]+) eye=([-\d.]+) edge=([-\d.]+)",after)]
    if ([row[0] for row in corners]!=list(range(340,536)) or
            any(abs(x-new[i][11])>.001 or not x<edge<r for i,r,x,edge in corners)):
        raise ValueError("Missing stop or near plane outside the capsule at the stop")
    margin,closest=min((r-edge,i) for i,r,x,edge in corners)
    dx=[r[11]-b[11] for b,r in zip(old,new)]
    dz=[r[13]-b[13] for b,r in zip(old,new)]
    dp=[r[7]-b[7] for b,r in zip(old,new)]
    for signal in (dx,dz,dp):
        if max(map(abs,signal[:340]))>.001 or max(map(abs,signal[535:]))>.06:
            raise ValueError("Lean appeared early or failed to settle")
    if not (5.8<dx[400]<6.01 and -3.81<dz[400]<-3.65 and -1.11<dp[400]<-.95 and
            1.6<dx[471]<1.8 and -1.2<dz[471]<-1. and -.4<dp[471]<-.2):
        raise ValueError("No loaded stride or aerial release")
    pitch=[r[7]-c[0] for r,c in zip(new,control)]
    peak=min(range(472,486),key=pitch.__getitem__)
    if not (476<=peak<=482 and -2.38<pitch[peak]<-2.2 and max(r[11] for r in new[484:504])<20.5):
        raise ValueError("Excess reach or compressed landing response")
    if any(pitch[i+1]<pitch[i]-.005 for i in range(peak,491)):
        raise ValueError("Repeated dip through landing and braking")
    return dict(world=base,path_error=error,before=prior,after=latest,contact=472,
                flat_clearance_cm=margin,closest_frame=closest,
                max_reach=max(r[11] for r in new[340:536]),
                lean={i:[dx[i],dz[i],dp[i]] for i in (400,471,490,535)},
                brake_forward=max(r[11] for r in new[484:504]),peak=peak,pitch=pitch[peak])


if __name__=="__main__":
    if len(sys.argv)!=3:
        raise SystemExit("PaceReport.py earlier.log lean.log")
    print(json.dumps(check_lean(*(Path(f).read_text(encoding="utf-8",errors="replace")
                                 for f in sys.argv[1:])),indent=2))
