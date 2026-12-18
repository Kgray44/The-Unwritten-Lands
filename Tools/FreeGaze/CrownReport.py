"""Validate overhead Windward comparisons. This measures the rig, not visible pixels."""
from pathlib import Path
import argparse
import math
import re
import json

DISTANCES=(325,270,225,190,150,325)


def parse(log):
    if any(bad in log for bad in ("LogPython: Error:", "Fatal error", "Ensure condition failed",
                                  "GAZE_STEPS FAIL","GAZE_STEPS DEFER")):
        raise ValueError("Incomplete run")
    done=re.findall(r"GAZE_STEPS PASS mode=(trail|rigid) frames=1260 shots=108\b",log)
    worlds=set(re.findall(r"GENESIS_ISLAND digest=([a-f0-9]{8}) ",log))
    if len(done)!=1 or len(worlds)!=1 or log.count("Log file closed,")!=1:
        raise ValueError("Ambiguous route, scene or shutdown")
    mode=done[0]
    changes=re.findall(r"GAZE_CROWN_VERTICAL leg=(\d+) shift=(-?[\d.]+)",log)
    markers=re.findall(r"GAZE_NEEDLES ([^\r\n]+)",log)
    branch=bool(markers)
    if branch and (mode!="trail" or changes or markers!=[
            "prepared","bound","frame=666 amount=1.0","frame=1170 amount=0.0","restored"] or
            any(bad in log for bad in ("Failed to compile Material", "LogMaterial: Error:", "LogShaderCompilers: Error:"))):
        raise ValueError("Invalid needle trial or shader failure")
    vertical=bool(changes)
    if vertical and (len(changes)!=len(DISTANCES) or any(
            int(n)!=i or abs(float(delta)-(DISTANCES[i]-325)*math.sin(math.radians(75.)))>.001
            for i,(n,delta) in enumerate(changes))):
        raise ValueError("Invalid height series")
    probes=[mode]+(["trailAhead"]*3 if mode=="trail" else [])+["crown"+str(325 if vertical else d) for d in DISTANCES]
    if (re.findall(r"GAZE_PROBE (\w+) PASS",log)!=probes or
            log.count("GAZE_PROBE ")!=len(probes)):
        raise ValueError("Failed or unexpected probe")
    shots=[int(i) for i in re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: 1014 x 550',log)]
    if len(shots)!=108 or shots!=list(range(shots[0],shots[0]+108)):
        raise ValueError("Nonconsecutive or missing shots")
    firs={}
    for key,data in re.findall(r"GAZE_FIR (SM_Fir(?:Nanite|Range)? \d+) (.*)",log):
        values=list(map(float,data.split()))
        if (key in firs or len(values)!=10 or not all(map(math.isfinite,values))
                or abs(math.hypot(*values[3:7])-1)>.001 or min(values[7:])<=0):
            raise ValueError("Invalid fir transform")
        firs[key]=values
    if not firs or len(firs)!=log.count("GAZE_FIR "):
        raise ValueError("Missing tree transforms")
    steps=[list(map(float,line.split())) for line in re.findall(r"GAZE_STEP (.*)",log)]
    if len(steps)!=720 or any(len(r)!=20 or r[0]!=i or not all(map(math.isfinite,r))
                             for i,r in enumerate(steps)):
        raise ValueError("Incomplete trajectory")
    xyz=steps[-1][1:4]
    if any(math.dist(row[1:4],xyz)>.01 or abs(row[10])>.01 or abs(row[11]-90.)>.01
           for row in steps[666:]):
        raise ValueError("Overhead turn moved the player or changed the lens")
    legs=[list(map(float,line.split())) for line in re.findall(r"GAZE_CROWN (.*)",log)]
    if len(legs)!=54 or log.count("GAZE_CROWN ")!=54:
        raise ValueError("Missing distance comparison")
    for i,r in enumerate(legs):
        leg,part=divmod(i,9)
        if (len(r)!=7 or not all(map(math.isfinite,r)) or r[:3]!=[leg,56+3*part,DISTANCES[leg]]
                or abs(r[3]-legs[part][3])>.01):
            raise ValueError("Unmatched view angles")
        if vertical and math.dist(r[4:6],legs[part][4:6])>.15:
            raise ValueError("Horizontal framing changed during height comparison")
        if leg==5 and math.dist(r[4:],legs[part][4:])>.1:
            raise ValueError("Initial framing failed to restore")
    if legs[0][3]-legs[8][3]<85. or legs[0][6]-legs[36][6]<120.:
        raise ValueError("Insufficient orbit or distance change")
    # At a fixed -75° the height difference must come from the
    # follow-distance change, independent of shoulder sway.
    for r in legs:
        achieved=(legs[0][6]-r[6])/math.sin(math.radians(75.))
        if abs((325-r[2])-achieved)>.15:
            raise ValueError("Unexpected distance, check for hard collision or unsettled boom")
    return dict(digest=worlds.pop(),mode=mode,vertical=vertical,branch=branch,trees=firs,steps=steps,legs=legs,shots=shots)


def match(a,b):
    if a["branch"] or b["branch"]:
        if (a["branch"]==b["branch"] or a["mode"]!=b["mode"] or a["vertical"] or b["vertical"]
                or a["steps"]!=b["steps"] or a["legs"]!=b["legs"]):
            raise ValueError("Require identical trail camera and poses with and without the trial")
    elif a["mode"]==b["mode"]:
        raise ValueError("Unmatched mode")
    if a["digest"]!=b["digest"] or a["trees"]!=b["trees"]:
        raise ValueError("Unmatched scene or mode")
    path=max(abs(x[k]-y[k]) for x,y in zip(a["steps"],b["steps"]) for k in (*range(12),15))
    yaw=max(abs(x[3]-y[3]) for x,y in zip(a["legs"],b["legs"]))
    if path>.001 or yaw>.01:
        raise ValueError("Unmatched player or orbit")
    return dict(player_error=path,yaw_error=yaw,
                relative_cm=[round(math.dist(x[12:15],y[12:15]),3)
                             for x,y in zip(a["steps"][678:704:2],b["steps"][678:704:2])])


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path",type=Path)
    parser.add_argument("reference",type=Path,nargs="?")
    args=parser.parse_args()
    def load(path):
        return parse(path.read_text(encoding="utf8",errors="replace"))
    run=load(args.path)
    result=dict(digest=run["digest"],mode=run["mode"],vertical=run["vertical"],branch=run["branch"],nearest_cm=min(
        math.hypot(*v[:2]) for v in run["trees"].values()),first=run["shots"][0],
        last=run["shots"][-1],heights=[r[6] for r in run["legs"][::9]])
    if args.reference:
        result.update(match(run,load(args.reference)))
    print(json.dumps(result))
    print("GAZE_CROWN_REPORT PASS")
