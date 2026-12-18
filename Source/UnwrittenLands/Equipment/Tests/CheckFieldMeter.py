"""Validate delayed engine luminance and counterfactual solver proposals only."""
import argparse
import math
from pathlib import Path
import re


def proposal(mode,ev):
    def clamp(x,lo,hi):
        return min(max(x,lo),hi)
    rate=4.*2.**ev
    if mode==1:
        iris=4.
    else:
        iris=clamp(math.sqrt(rate/(125. if mode==2 else 50.)),1.8,16.)
    iso=400. if mode!=4 else clamp(5000.*iris**2/2.**ev,50.,12800.)
    seconds=1./125 if mode==2 else clamp(100.*iris**2/iso/2.**ev,1./8000,30.)
    return iris,seconds,iso


def check(log):
    if log.count("FIELD_WALK PASS")!=1 or re.search("FIELD_WALK (FAIL|DEFER)|LogPython: Error:|Fatal error|Ensure condition failed",log):
        raise ValueError("Incomplete solo run")
    samples = {}
    for line in log.splitlines():
        if "FIELD_METER frame=" in line:
            fields = dict(item.split("=") for item in line.split("FIELD_METER ")[1].split())
            frame = int(fields["frame"])
            assert frame not in samples
            y,gain,white,ev = (float(fields[k]) for k in ("average","exposure","max","reference"))
            assert min(y,gain,white)>0 and all(map(math.isfinite,(y,gain,white,ev)))
            assert abs(math.log2(y/(.18*white))-ev)<.00001
            samples[frame]=(ev,set())
        if "FIELD_PROPOSAL frame=" in line:
            fields = dict(item.split("=") for item in line.split("FIELD_PROPOSAL ")[1].split())
            ev,modes = samples[int(fields["frame"])]
            mode = int(fields["mode"])
            assert mode not in modes and mode in (1,2,3,4)
            f,t,iso,residual = (float(fields[k]) for k in ("iris","seconds","iso","residual"))
            assert 1.8<=f<=16. and 1/8000<=t<=30 and 50<=iso<=12800
            assert abs(ev-math.log2(f*f/t*100./iso)-residual)<.00001
            assert all(math.isclose(a,b,rel_tol=2.e-6,abs_tol=1.e-10)
                       for a,b in zip((f,t,iso),proposal(mode,ev)))
            assert mode==4 or iso==400.
            if mode==1:
                assert f==4.
            if mode==2:
                assert t==1/125
            modes.add(mode)
    assert len(samples)>=3 and all(len(m)==4 for _,m in samples.values())
    values = [v for v,_ in samples.values()]
    assert max(values)-min(values)>.05
    print("PASS delayed engine luminance arithmetic",len(samples),min(values),max(values),
          "unavailable",log.count("FIELD_METER unavailable"))
    print("The solver outputs were proposals. No active metering or response-time claim.")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    check(parser.parse_args().log.read_text(encoding="utf-8-sig",errors="replace"))
