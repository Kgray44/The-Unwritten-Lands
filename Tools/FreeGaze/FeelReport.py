"""Matched 60 Hz Windward runs. Old is a recorded 088 default, not 088 at 100%."""
import json
import math
from pathlib import Path
import re
import statistics
import sys
from StepReport import check_route, read, spread


def observed(log, mode, *, inspecting=False):
    previews=[]
    if mode=="trail":
        marker="GAZE_PROBE trailAhead PASS"
        previews=[tuple(map(float,v.split())) for v in re.findall(r"GAZE_TRAIL_AHEAD (.*)",log)]
        if log.count(marker)!=3 or len(previews)!=3 or any(len(p)!=3 or
                not all(map(math.isfinite,p)) for p in previews):
            raise ValueError("Missing shoulder predictions")
        log=log.replace(marker,"")
    digest,rows=read(log,mode,inspecting=inspecting)
    control=re.findall(r"GAZE_CONTROL (\d+) (\S+) (\S+)",log)
    if [int(n) for n,_,_ in control]!=list(range(720)) or log.count("GAZE_CONTROL ")!=720:
        raise ValueError("Missing control rotation")
    angles=[(float(p),float(y)) for _,p,y in control]
    limit=2.401 if mode in ("full","natural") else .001
    if any(not math.isfinite(p+y) or abs(p-r[7])>limit or abs(y-r[8])>.001
           for (p,y),r in zip(angles,rows)):
        raise ValueError("Unexpected pitch, yaw lag or invalid input")
    return digest,rows,angles,previews


def check_inspection(full, inspected):
    scene,base,control,_=observed(full,"full")
    other,actual,held,_=observed(inspected,"full",inspecting=True)
    if scene!=other or held!=control or any(r[10]>45.1 for r in actual[470:485]) or any(
            abs(r[10]-90.)>.01 for r in actual[:420]+actual[575:]):
        raise ValueError("Missing held inspection or control mismatch")
    travel=max(abs(r[j]-b[j]) for r,b in zip(actual,base) for j in (*range(7),8,9,14))
    error=max(abs((r[7]-p[0])-(b[7]-p[0])*(r[10]/90.)**2)
              for r,b,p in zip(actual,base,control))
    low=min(r[7]-p[0] for r,p in zip(actual[470:485],control[470:485]))
    if travel>.001 or error>.0001 or not -.601<low<-.25:
        raise ValueError(f"Inspection mismatch {travel}, {error}, {low}")
    return dict(movement_error=travel,pitch_error=error,landing_pitch=low)


def compare_feel(old, steady, natural, full, rigid, trail, inspected=None):
    # Validate the same path but not a pre-088 limit on vertical travel.
    # The shipped touchdown already consumed extra lag during descent.
    reference,previous=read(old,"natural")
    _,_,contact=check_route(previous)
    results={}
    worst=0.
    for mode,log in (("steady",steady),("natural",natural),("full",full),
                     ("rigid",rigid),("trail",trail)):
        digest,rows,angles,previews=observed(log,mode)
        if digest!=reference:
            raise ValueError("Different scene")
        for r,b,(pitch,yaw) in zip(rows,previous,angles):
            worst=max(worst,abs(pitch-b[7]),abs(yaw-b[8]),
                      *(abs(r[j]-b[j]) for j in (*range(7),8,9,10,14)))
        if worst>.001:
            raise ValueError(f"Movement or control changed by {worst}")
        results[mode]=rows

    def describe(rows):
        mid=results["steady"]
        dy=[r[12]-b[12] for r,b in zip(rows,mid)]
        dz=[r[13]-b[13] for r,b in zip(rows,mid)]
        nod=[r[7]-b[7] for r,b in zip(rows,mid)]
        ankle=[r[17]-r[18] for r in rows]
        support=max(statistics.correlation(ankle[202:329],dy[202+k:329+k]) for k in range(7))
        world=[r[2]+r[13] for r in rows]
        if support<.5 or max(map(abs,nod[265:295]))>.001:
            raise ValueError("Footfall or downward stabilization missing")
        return dict(idle_cm=spread(dz[:156]),idle_deg=spread(nod[:156]),
                    walk_cm=spread(dz[202:335]),sway_cm=spread(dy[202:335]),
                    support=support,walk_deg=spread(nod[181:221]),
                    run_deg=spread(nod[368:398]),run_cm=spread(dz[368:398]),
                    impact_cm=min(dz[contact:contact+12]),impact_deg=min(nod[contact:contact+12]),
                    touchdown_cm=[world[j]-world[j-1] for j in range(contact-1,contact+4)],
                    max_deg=max(map(abs,nod)))

    before=describe(previous)
    regular=describe(results["natural"])
    high=describe(results["full"])
    for key in ("idle_cm","sway_cm","walk_cm","idle_deg","walk_deg","run_deg"):
        if not before[key]<regular[key]<high[key]:
            raise ValueError(f"Missing range {key} {before[key]}, {regular[key]}, {high[key]}")
    if not high["impact_cm"]<regular["impact_cm"]<before["impact_cm"] or high["impact_deg"]>-.8:
        raise ValueError("Missing landing response")
    rigid,track=results["rigid"],results["trail"]
    delta=[math.dist(r[11:14],t[11:14]) for r,t in zip(rigid,track)]
    forward=[r[11]-t[11] for r,t in zip(rigid,track)]
    side=[(t[12]-r[12])*math.cos(math.radians(t[8]))-
          (t[11]-r[11])*math.sin(math.radians(t[8])) for r,t in zip(rigid,track)]
    future=[math.dist(p,[track[i][j]+track[i][j+11] for j in range(3)])
            for p,i in zip(previews,(650,656,662))]
    shoulder=dict(walk_back_cm=statistics.median(forward[201:221]),
                  sprint_back_cm=statistics.median(forward[375:400]),
                  brake_cm=delta[505],turn_cm=max(side[637:662]),
                  prediction_error_cm=future)
    # 093 used 10.5 percent extension. The new follow caps at 13.5
    # percent. Keep the original range for archived trials.
    current="GAZE_HUMAN_FOLLOW " in trail
    lo,hi=(40.,44.) if current else (20.,36.)
    if not (max(delta[:155])<.01 and 3.<shoulder["walk_back_cm"]<(15. if current else 14.) and
            lo<shoulder["sprint_back_cm"]<hi and 0.<delta[505]<delta[490]
            and 2.<shoulder["turn_cm"]<19. and max(future)<.5):
        raise ValueError(f"Shoulder route {shoulder}")
    return dict(island=digest,inspection=check_inspection(full,inspected) if inspected else None,frames=720,movement_or_control_error=worst,contact=contact,
                old_default=before,new_default=regular,full=high,shoulder=shoulder)


if __name__=="__main__":
    report=compare_feel(*(Path(n).read_text(encoding="utf-8",errors="replace") for n in sys.argv[1:]))
    print(json.dumps(report,indent=2))
    print("GAZE_FEEL_REPORT PASS")
