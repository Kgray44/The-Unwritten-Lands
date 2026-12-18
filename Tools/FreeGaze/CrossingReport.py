"""Compare the exact same first-person walk with and without wet sole response."""
import math
from pathlib import Path
import re
import sys


def read(text):
    flags,=re.findall(r"^LogInit: Command Line: (.*)$",text,re.M)
    flags=set(flags.lower().split())
    if not {"-gazecrossing","-freegaze","-waymarktest","-fps=60","-benchmark",
            "-deterministic","-renderoffscreen","-wayfinderskipfront"}<=flags:
        raise ValueError("Wrong route")
    if (text.count("Log file closed,")!=1 or text.count("GAZE_CROSS ")!=1 or
            set(re.findall(r"GENESIS_ISLAND digest=(\w+)",text))!={"84a44bd3"} or
            re.search(r"LogPython: Error:|Fatal error|Ensure condition failed|GAZE_.* (?:FAIL|DEFER)",text)):
        raise ValueError("Invalid session")
    (wet,shots),=re.findall(r"GAZE_CROSS PASS frame=540 wet=(\d+) shots=(\d+)",text)
    frames=re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: (\d+ x \d+)',text)
    n=150 if "-gazefilm" in flags else 0
    if int(shots)!=n or len(frames)!=n or (n and (len(set(w for _,w in frames))!=1 or
            [int(i) for i,_ in frames]!=list(range(int(frames[0][0]),int(frames[0][0])+n)))):
        raise ValueError("Incomplete film")
    def rows(label,length):
        result=[list(map(float,l.split())) for l in re.findall(f"GAZE_CROSS_{label} (.*)",text)]
        if any(len(r)!=length or not all(map(math.isfinite,r)) for r in result):
            raise ValueError("Bad sample")
        return result
    positions=rows("SAMPLE",10)
    plants=rows("PLANT",5)
    if ([r[0] for r in positions]!=list(range(50,541)) or
            [p[0] for p in plants]!=sorted(set(p[0] for p in plants)) or
            any(side not in (0,1) or body not in (0,1) or creek not in (0,1) or depth<0.
                or (creek and not depth) for _,side,creek,depth,body in plants)):
        raise ValueError("Step order")
    wet_steps=[p for p in plants if p[2] and p[3]>1.]
    if (not wet_steps or wet_steps[0][0]<=52 or wet_steps[-1][0]>=540 or int(wet)!=sum(p[2] for p in plants) or
        plants[0][3] or plants[-1][3] or positions[-1][9] or positions[-1][2]>=-2700.):
        raise ValueError("Missing dry or wet leg")
    return positions,plants,frames


def compare(a,b):
    old,steps,frames=read(a)
    new,plants,captures=read(b)
    if steps!=plants or [w for _,w in frames]!=[w for _,w in captures] or (
            frames and set(frames)&set(captures)):
        raise ValueError("Unmatched contacts or films")
    # The walker is facing -Y. A rightward eye correction is world +X.
    fixed=max(abs(p[i]-q[i]) for p,q in zip(old,new) for i in (1,2,3,4,6,7,8,9))
    dx={int(p[0]):q[5]-p[5] for p,q in zip(old,new)}
    wet=[p for p in plants if p[2] and p[3]>1.]
    if fixed>.002 or max(abs(d) for d in dx.values())>1.401:
        raise ValueError("Unexpected change to the walk or view")
    if max(abs(d) for i,d in dx.items() if i<wet[0][0]-1)>.002 or abs(dx[540])>.002:
        raise ValueError("Response before or after crossing")
    if not any((1.-2.*left)*dx[i]>.03 for start,left,*_ in wet for i in range(int(start),min(int(start)+10,541))):
        raise ValueError("Missing lateral response to support")
    return dict(samples=len(dx),steps=len(steps),wet=len(wet),first_wet=wet[0],other_error=fixed,
                shift_cm=[min(dx.values()),max(dx.values())],final=dx[540])


if __name__=="__main__":
    print(compare(*(Path(p).read_text(encoding="utf-8-sig") for p in sys.argv[1:])))
