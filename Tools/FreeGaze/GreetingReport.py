"""Read-only agreement checks for an offscreen local two-world greeting."""
import ast
import json
import math
from pathlib import Path
import re
import sys


def inspect(text):
    if text.count("Log file closed,")!=1 or re.search(
            r"GAZE_.* (?:FAIL|DEFER)|LogPython: Error:|Ensure condition failed|Fatal error",text):
        raise ValueError("Incomplete greeting")
    flags,=re.findall(r"^LogInit: Command Line: (.*)$",text,re.M)
    words=flags.lower().split()
    required={"-freegaze","-gazepair","-gazegreeting","-wayfinderpair","-companiontest",
              "-unattended","-waymarktest","-renderoffscreen","-deterministic","-benchmark","-fps=60"}
    if not required<=set(words) or [w for w in words if w.startswith("-multihome=")]!=["-multihome=127.0.0.1"]:
        raise ValueError("Not the local paired trial")
    if set(re.findall(r"GENESIS_ISLAND digest=(\w+)",text))!={"84a44bd3"}:
        raise ValueError("Unexpected world")
    end="GAZE_GREETING PASS frame=225"
    reset="GAZE_GREETING_SETTINGS PASS"
    if text.count(end)!=1 or text.count(reset)!=1 or text.index(end)>text.index(reset):
        raise ValueError("Missing greeting or settings restoration")
    peer,=re.findall(r"GAZE_GREETING_RETURN peer_excursion_cm=([\d.]+) shots=(\d+)",text)
    motion,count=float(peer[0]),int(peer[1])
    if not math.isfinite(motion) or motion>1.:
        raise ValueError(f"Peer moved by {motion} cm")
    shots=re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: (\d+) x (\d+)',text)
    if count!=(90 if "-gazefilm" in words else 0) or len(shots)!=count:
        raise ValueError("Unexpected recording length")
    if count:
        if len(set(s[1:] for s in shots))!=1:
            raise ValueError("Mixed viewport sizes")
        start=int(shots[0][0])
        if [int(k) for k,w,h in shots]!=list(range(start,start+count)):
            raise ValueError("Noncontiguous captures")
    rows=re.findall(r"GAZE_GREETING_FRAME f=(\d+) yaw=([\d.]+) gap=([\d.]+) heads=(\[.+?\]) hands=(\[.+?\])",text)
    if [int(v[0]) for v in rows]!=[65,131,151,219]:
        raise ValueError("Missing view readings")
    result=[]
    for f,yaw,dist,heads,hands in rows:
        yaw,dist=float(yaw),float(dist)
        top,grip=ast.literal_eval(heads),ast.literal_eval(hands)
        if (not math.isfinite(yaw+dist) or len(top)!=2 or len(grip)!=2 or
            any(not math.isfinite(x+y) for x,y in top+grip)):
            raise ValueError("Invalid projection")
        spacing=100.*abs(top[0][0]-top[1][0])
        if f in ("131","151"):
            if not (60.<yaw<103. and 150.<dist<result[0]["distance_cm"]-30. and spacing>12.):
                raise ValueError("Did not reframe both players")
            if any(not (.025<x<.975 and .025<y<.975) for x,y in top+grip):
                raise ValueError("Head or hand near edge")
        elif yaw>=1. or (result and abs(dist-result[0]["distance_cm"])>=3.):
            raise ValueError("Original view not restored")
        result.append(dict(frame=int(f),angle_deg=yaw,distance_cm=dist,head_gap_percent=round(spacing,2)))
    return dict(view=result,peer_excursion_cm=motion,captures=count,source=shots[0] if shots else None)


if __name__=="__main__":
    print(json.dumps(inspect(Path(sys.argv[1]).read_text(encoding="utf-8-sig")),indent=2))
