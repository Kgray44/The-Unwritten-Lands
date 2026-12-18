"""Confirm forward progress and independent turns use the same movement in two actual sessions."""
import math
from pathlib import Path
import re
import sys


def track(text,ahead):
    marker=f"GAZE_GLANCE PASS ahead={int(ahead)} frame=409 shots="
    if (text.count("Log file closed,")!=1 or text.count("GAZE_GLANCE ")!=1 or marker not in text
        or re.search(r"LogPython: Error:|Fatal error|Ensure condition failed|GAZE_.* (?:FAIL|DEFER)",text)):
        raise ValueError("Incomplete walk")
    if set(re.findall(r"GENESIS_ISLAND digest=(\w+)",text))!={"84a44bd3"}:
        raise ValueError("Windward world mismatch")
    flags,=re.findall(r"^LogInit: Command Line: (.*)$",text,re.M)
    flags=set(flags.lower().split())
    if not {"-freegaze","-gazeprobe","-gazeglance","-benchmark","-fps=60","-deterministic"}<=flags or (
        "-gazeahead" in flags)!=ahead:
        raise ValueError("Incorrect session")
    expected=180 if "-gazefilm" in flags else 0
    if marker+str(expected)+"\n" not in text or text.count('Tracing Screenshot "ScreenShot')!=expected:
        raise ValueError("Capture count")
    rows=[tuple(map(float,line.split())) for line in re.findall("GAZE_GLANCE_SAMPLE (.*)",text)]
    if [row[0] for row in rows]!=list(range(50,410)) or any(
            len(r)!=9 or not all(map(math.isfinite,r)) for r in rows):
        raise ValueError("Missing or corrupt sample")
    body=[tuple(map(float,line.split())) for line in re.findall("GAZE_GLANCE_BODY (.*)",text)]
    if ([b[0] for b in body]!=list(range(50,410)) or
        any(len(b)!=5 or not (0.<b[1]<=4.05) or not all(0.<n<120. for n in b[2:]) for b in body)):
        raise ValueError("Invalid eye plane or joint sample")
    turn=[row[-1] for row in rows]
    if max(map(abs,turn))>(.05 if ahead else 82.01) or any(abs(turn[i-50])>.05 for i in (185,319,365,409)):
        raise ValueError("Incomplete return")
    if not ahead and (turn[90]<81.9 or turn[215]>-81.9):
        raise ValueError("Turn missing")
    for start in (146,273):
        tail=[abs(y) for y in turn[start-50:start-50+38]]
        if any(b-a>.001 or a-b>5.502 for a,b in zip(tail,tail[1:])):
            raise ValueError("Turn snapped or rebounded")
    forecast=[float(y) for y in re.findall(r"GAZE_GLANCE_AHEAD yaw=([-0-9.]+) pitch=",text)]
    if len(forecast)!=6 or text.count("GAZE_PROBE glanceAhead PASS")!=6:
        raise ValueError("Missing live view prediction")
    if any(abs(y-turn[f+6-50])>.2 for y,f in zip(forecast,(121,140,149,249,265,276))):
        raise ValueError("Held or released forecast missed the 100 ms mark")
    observations=re.findall(r"GAZE_GLANCE_HELD valid=([01]) yaw=([-0-9.]+) pitch=([-0-9.]+)",text)
    down=re.findall(r"GAZE_GLANCE_DOWN (\d+) ([-0-9.]+)",text)
    if [int(f) for f,_ in down]!=[140,265]:
        raise ValueError("Missing pitch at turn limits")
    rendered={int(f):float(p) for f,p in down}
    if len(observations)!=6:
        raise ValueError("Missing voluntary observation samples")
    for (valid,yaw,pitch),f in zip(observations,(121,140,149,249,265,276)):
        expected=not ahead and f in (121,140,249,265)
        if int(valid)!=expected or abs(float(yaw)-(turn[f-50] if expected else 0.))>.02:
            raise ValueError("Released or missing voluntary observation")
        if expected and f in rendered:
            if not -84.01<=float(pitch)<-10. or abs(float(pitch)-rendered[f])>2.51:
                raise ValueError("Unrelated pitch at held limit")
            continue
        # Other held samples predate the scripted look down. Aim should not
        # contain the eye's breathing or locomotion pitch.
        if abs(math.remainder(float(pitch)-(rows[f-50][7] if expected else 0.),360.))>.02:
            raise ValueError("Observation pitch follows cosmetic motion")
    return rows,body


def compare(straight,looking):
    (a,base),(b,samples)=track(straight,True),track(looking,False)
    travel=max(math.dist(x[1:4],y[1:4]) for x,y in zip(a,b))
    difference=max(abs(x[n]-y[n]) for x,y in zip(a,b) for n in range(4,8))
    if max(travel,difference)>.001:
        raise ValueError(f"Path or input mismatch {travel}, {difference}")
    def clearance(records):
        return {name:min(m[i] for m in records)
                for i,name in enumerate(("neck","left_arm","right_arm"),2)}
    return dict(samples=len(a),path_error_cm=travel,turns=(b[90][-1],b[215][-1]),
                near_max_cm=max(m[1] for m in base+samples),corners=4*(len(base)+len(samples)),
                joint_margin_cm={"straight":clearance(base),"looking":clearance(samples)})


if __name__=="__main__":
    print(compare(*(Path(p).read_text(encoding="utf-8-sig") for p in sys.argv[1:])))
