"""Validate one Windward held-look pass. Return per-probe errors in degrees."""
import math
from pathlib import Path
import re
import sys


def inspect(text):
    args,=re.findall(r"^LogInit: Command Line: (.*)$",text,re.M)
    flags=set(args.lower().split())
    if (not {"-gazeheldswitch","-gazeprobe","-freegaze","-waymarktest","-deterministic",
             "-unattended","-renderoffscreen","-fps=60","-benchmark"}<=flags or
            set(re.findall(r"GENESIS_ISLAND digest=(\w+)",text))!={"84a44bd3"} or
            text.count("GAZE_SWITCH PASS frame=479")!=1 or text.count("Log file closed,")!=1 or
            re.search("GAZE_.* (?:FAIL|DEFER)|LogPython: Error:|Fatal error|Ensure condition failed",text)):
        raise ValueError("Unqualified walk")
    shots=re.findall(r'\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "ScreenShot(\d+)" taken with size: (\d+ x \d+)',text)
    if len(shots)!=(240 if "-gazefilm" in flags else 0):
        raise ValueError("Wrong shot count")
    if any(int(t)!=(int(shots[0][0])+2*i)%1000 or int(n)!=int(shots[0][1])+i or dim!=shots[0][2]
           for i,(t,n,dim) in enumerate(shots)):
        raise ValueError("Discontinuous film")
    views=(44,86,120,178,250,292,370,382)
    probes=(46,54,96,108,137,253,263,310,384,395)
    expected={4:"walkDown",410:"walkUp",12:"lookDown",132:"lookUp",210:"lookDown",
              304:"lookUp",350:"lookDown",391:"lookUp"}
    for v in views:
        expected[v-2]="viewDown"
        expected[v]="viewUp"
    edges=[]
    at=-1
    for sample,edge in re.findall(r"GAZE_SWITCH_VIEW (\d+) |GAZE_PROBE ((?:view|look|walk)(?:Down|Up)) PASS",text):
        if sample:
            at=int(sample)
        else:
            edges.append((at,edge))
    changes=re.findall(r"GENESIS_VIEW first=([01]) pawn=(\S+)",text)
    if (edges!=sorted(expected.items()) or [i for i,_ in changes]!=["1","0"]*4 or
            len({actor for _,actor in changes})!=1):
        raise ValueError("Missing controller edge or perspective change on the same pawn")
    rows={}
    future={}
    balance=[]
    for kind,value in re.findall(r"GAZE_SWITCH_(VIEW|PREVIEW) (.*)",text):
        if kind=="VIEW":
            row=list(map(float,value.split()))
            if len(row)!=8 or not all(map(math.isfinite,row)) or row[0]!=len(rows):
                raise ValueError("Missing view")
            i=len(rows)
            _,eye,yaw,control,body,gap,x,y=row
            if (eye!=sum(v<i for v in views)%2 or not 0.<gap<410. or
                (i<=434 and (abs(body)>=.1 or abs(control)>=.01)) or
                (i>0 and abs(yaw-rows[i-1][2])>6.21)):
                raise ValueError("Unexpected heading, transition or jump")
            rows[i]=row
        else:
            i=len(rows)-1
            if i not in probes or i in future:
                raise ValueError("Misplaced preview")
            match=re.fullmatch(r"eye=([\d.]+) yaw=([-.\d]+) alt=([01]) balance=([-.\d]+)",value)
            if not match or int(match[3])!=int(12<i<=132 or 210<i<=304 or 350<i<=391):
                raise ValueError("Free look was not held or released as requested")
            weight,predicted=map(float,match.groups()[:2])
            balance.append(abs(float(match[4])))
            if not balance[-1]<.01:
                raise ValueError("Forward travel picked up a sidestep from the view")
            if not (0.<=weight<=1. and abs(predicted)<180.):
                raise ValueError("Invalid preview")
            if i in (46,54,96,108,137,253,263,310,384) and not 0.<weight<1.:
                raise ValueError("Switch was not active")
            future[i]=predicted
    if len(rows)!=480 or tuple(future)!=probes or text.count("GAZE_PROBE heldSwitch PASS")!=len(probes):
        raise ValueError("Incomplete route")
    for i,yaw in {43:44.1,70:63.7,114:44.1,131:44.1,174:0.,249:-159.25,289:-82.,303:-82.,
                  349:0.,381:29.4,389:29.4,432:0.}.items():
        if abs(rows[i][2]-yaw)>.2:
            raise ValueError(f"Wrong held angle at {i}")
    travel=math.dist(rows[0][6:],rows[479][6:])
    # Default arrival faces +X. A V or Alt edge must never suspend W
    # or steer the walking trajectory across the slope.
    if (max(abs(r[7]-rows[0][7]) for r in rows.values())>1. or
            any(rows[i][6]<=rows[i-1][6] for i in range(40,410))):
        raise ValueError("Interrupted or diverted forward travel")
    if travel<2000. or abs(rows[479][3])<=5.:
        raise ValueError("Missing travel or ordinary steering after release")
    errors={i:round(abs(rows[i+6][2]-predicted),5) for i,predicted in future.items()}
    if max(errors.values())>.20:
        raise ValueError(f"Prediction missed 100 ms comparison {errors}")
    return dict(travel_cm=travel,angles_deg=errors,max_false_strafe_cm=max(balance),
                max_body_deg=max(abs(rows[i][4]) for i in range(435)),
                max_control_deg=max(abs(rows[i][3]) for i in range(435)),
                frames=(shots[0],shots[-1]) if shots else None)


if __name__=="__main__":
    print(inspect(Path(sys.argv[1]).read_text(encoding="utf-8-sig")))
