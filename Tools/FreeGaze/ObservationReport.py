"""Compare the two recorded Windward walks without using the video clock as performance evidence."""
import argparse
from pathlib import Path
import math
import re
import statistics
import json
from FeelReport import observed
from StepReport import spread,check_route


def frames(text):
    ids=list(map(int,re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: 1014 x 550',text)))
    if len(ids)!=600 or ids!=list(range(ids[0],ids[0]+600)):
        raise ValueError("Require the original continuous film")
    return [ids[0],ids[-1]]


def brake(track,axis,start,end):
    # Fixed yaw and no active wall on either stop. Reject a rebound or
    # lateral snap even when measured free-look prediction is correct later.
    distance=[track[0][axis]-x[axis] for x in track[start:end]]
    if (distance[0]<10. or min(distance)<-.02 or distance[-1]>3. or
            any(b-a>.05 for a,b in zip(distance,distance[1:]))):
        raise ValueError(f"Unexpected reversal on axis {axis}, peak {max(distance)} end {distance[-1]}")
    return [round(distance[j],4) for j in [0,6,12,-1]]


def eye_response(samples,angles):
    for a,b in zip(samples,angles):
        if abs(a[7]-b[0])>2.401 or abs(a[8]-b[1])>.001:
            raise ValueError("Orientation discontinuity")
    pitch=[r[7]-a[0] for r,a in zip(samples,angles)]
    touchdown,=[i for i in range(1,720) if samples[i][6] and not samples[i-1][6]]
    return dict(landing=touchdown,pitch_min_deg=min(pitch[touchdown:touchdown+14]),
                walk_y_cm=spread([r[12] for r in samples[202:335]]),
                sprint_x_cm=spread([r[11] for r in samples[368:398]]),
                sidestep_y_cm=statistics.median([r[12] for r in samples[566:601]]),
                brake_pitch_deg=min(pitch[484:511]),brake_reach_cm=max(r[11] for r in samples[484:511]))


def provenance(old,new,mode):
    if ("GAZE_STRIDE " in old or new.count("GAZE_STRIDE v8 profile="+mode)!=1 or
            "GAZE_HUMAN_FOLLOW enabled" in old or
            new.count("GAZE_HUMAN_FOLLOW enabled")!=int(mode=="trail")):
        raise ValueError("Different camera revisions required")
    prior,latest=frames(old),frames(new)
    if prior[1]>=latest[0]:
        raise ValueError("Overlapping or reordered film")
    return prior,latest


def compare(old,new,mode):
    prior,latest=provenance(old,new,mode)
    for text in (old,new):
        if ("-GazeNoSway" in text or "-GazeProbe" not in text or
                "-GazeFilm" not in text or "GAZE_STEPS FAIL" in text):
            raise ValueError("Wrong route")
    a,b=[observed(text,mode) for text in (old,new)]
    if a[0]!=b[0] or a[2]!=b[2]:
        raise ValueError("Different world or input")
    for before,after in zip(a[1],b[1]):
        if any(abs(before[j]-after[j])>.001 for j in (*range(7),8,9,10,14,16,17,18)):
            raise ValueError("Movement, body pose or optics differ")
    result=dict(scene=a[0],before=prior,after=latest)
    if mode=='trail':
        def follow(data):
            _,rows,_,previews=data
            predicted=[math.dist(p,[rows[i][j]+rows[i][j+11] for j in range(3)])
                       for p,i in zip(previews,(650,656,662))]
            if max(predicted)>.5:
                raise ValueError("Stale prediction")
            return dict(sprint_radius_cm=statistics.median(math.dist(r[11:14],[0,0,0]) for r in rows[375:400]),
                        sprint_brake_cm=brake(rows,11,484,535),side_brake_cm=brake(rows,12,610,636),
                        worst_turn_prediction_cm=max(predicted))
        result.update(previous=follow(a),candidate=follow(b))
    else:
        for data in (a,b):
            check_route(data[1])
        result.update(previous=eye_response(a[1],a[2]),candidate=eye_response(b[1],b[2]))
    return result


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("view",choices=("natural","full","trail"))
    cli.add_argument("old",type=Path)
    cli.add_argument("new",type=Path)
    args=cli.parse_args()
    print(json.dumps(compare(args.old.read_text(encoding="utf8",errors="replace"),
                             args.new.read_text(encoding="utf8",errors="replace"),args.view),indent=2))
