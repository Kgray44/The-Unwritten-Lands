"""Review intervals between actual UE ticks on the fixed simulation path.

Use only -LandscapeTiming logs with no screenshots or film. Numbers include
logging, the render queue and other load on the host. They do not measure GPU
time, uncapped play, real-time movement, or package frame rate.
"""
import argparse
import math
from pathlib import Path
import re
from statistics import fmean

from Compare import matching_run, notice, pairs, read, require, WARMUP

TICK = re.compile(r"LANDSCAPE timing frame=(\d+) clock=([\d.]+)")
END = 850+5*288


def intervals(lines):
    ticks = [(int(k),float(t)) for k,t in TICK.findall(lines)]
    require([k for k,_ in ticks]==list(range(WARMUP,WARMUP+END+1)), "tick sequence")
    result = [1000.*(b-a) for (_,a),(_,b) in zip(ticks,ticks[1:])]
    require(all(x>0 and math.isfinite(x) for x in result), "non-increasing tick")
    return result


def metrics(sample):
    ordered = sorted(sample)
    n = len(sample)
    require(n>0,"empty interval")
    def pct(q):
        return ordered[math.ceil(q*n)-1]
    return dict(n=n,mean=fmean(sample),median=pct(.50),p95=pct(.95),p99=pct(.99),
                maximum=ordered[-1],over33=sum(x>1000/30 for x in sample),
                over50=sum(x>50 for x in sample),over100=sum(x>100 for x in sample))


def check_scarp(body,omit):
    counts=re.findall(r"LANDSCAPE batch=Scarp instances=(\d+)",body)
    probes=re.findall(r"LANDSCAPE scarp_probes=(\d+) accepted=(\d+) rejected=(\d+)",body)
    require(len(probes)==1,"missing scarp work")
    n,accepted,rejected=map(int,probes[0])
    require(n==accepted+rejected and 0<=n<=82944, "invalid placement count")
    if omit:
        require(not counts and n==0,"unexpected scarp")
    else:
        require(counts==[str(accepted)] and 0<accepted<=1200,"missing or over-budget scarp")


def paired(control, active, scarp=False, *, diagnostic=False, ground=False):
    a=read(control,int(scarp),False,visual_only=diagnostic,ground=ground)
    b=read(active,1,False,visual_only=diagnostic,ground=ground)
    steady=lambda d:{k:v for k,v in d.items() if k>=WARMUP}
    a,b=steady(a),steady(b)
    require(a.keys()==b.keys() and not pairs(a,b),"pose or climate mismatch")
    result=[]
    for path in (control,active):
        body=path.read_text(encoding="utf-8-sig",errors="replace")
        commands=[line for line in body.splitlines() if "LogInit: Command Line:" in line]
        require(len(commands)==1 and "-LandscapeTiming" in commands[0] and
                "-LandscapeFilm" not in commands[0], "not a dedicated timing run")
        omit=path==control and scarp
        require(("-LandscapeOmitScarp" in commands[0])==omit,"wrong omission setting")
        if path==active or scarp:
            check_scarp(body,omit)
        result.append(intervals(body))
    return result


def report(control,active,scarp=False,diagnostic=False,ground=False):
    matching_run(control,active,timing=True,scarp=scarp)
    samples=paired(control,active,scarp,diagnostic=diagnostic,ground=ground)
    print("Game-thread tick intervals, ms. Warmup excluded",WARMUP,"frames. No other exclusions.")
    parts=[("overall",0,END),("ford",0,195),("return",195,337),("sprint",337,678),
           ("strand",678,850)]
    for i in range(5):
        parts.append((f"weather{i+1}",850+288*i,850+288*(i+1)))
    for label,lo,hi in parts:
        for name,values in zip(("without_scarp" if scarp else "stock","stand"),samples):
            sample=values[lo:hi]
            m=metrics(sample)
            print(label,name,"peak_at_frame",WARMUP+lo+sample.index(max(sample)),
                  " ".join(f"{k}={round(v,3)}" for k,v in m.items()))

    # Allow inspection of timing costs while diagnosing a failed contact
    # test. The command must still fail and retain the original warning.
    if diagnostic:
        for path in ([active,control] if scarp else [active]):
            issue=notice(path.read_text(encoding="utf-8-sig",errors="replace"),ground)
            require(not issue,issue)


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("control",type=Path)
    ap.add_argument("active",type=Path)
    ap.add_argument("--diagnostic",action="store_true",
                    help="Print intervals before returning a failed trunk audit")
    ap.add_argument("--ground",action="store_true")
    ap.add_argument("--scarp",action="store_true")
    report(**vars(ap.parse_args()))
