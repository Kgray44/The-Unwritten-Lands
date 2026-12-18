"""Check private oblique contact diagnostics without changing the axial gate.

Each row encodes both directions across two diameters. Compare the original
and candidate before and after planting. An unchanged missed axial contact
is still a failure in Probes.py and in the default image and timing checks.
"""
import argparse
import re
from pathlib import Path
import Probes
from Compare import matching_run, pairs, read, require, WARMUP


ENTRY=re.compile(r"LANDSCAPE diameters frame=(\d+) sample=(\d+) world=(\d+) simple=(\d+) "
                 r"pawn=(\d+) direct=(\d+) scene_sweep=(\d+) body_sweep=(\d+)")
NAMES=("world","simple","pawn","direct","scene capsule","body capsule")


def diameters(body):
    rows=ENTRY.findall(body)
    require(len(rows)==body.count("LANDSCAPE diameters ")==32,"missing or duplicated diameter checks")
    result={}
    for n,row in enumerate(rows):
        f,i,*bits=map(int,row)
        require((f,i)==(Probes.FRAMES[n//16],n%16),"sample sequence")
        require(all(0<=b<=15 for b in bits),"invalid four-direction mask")
        result[f,i]=tuple(bits)
    return result


def inspect_pair(original,trial,ground=False):
    baseline=None
    failed=False
    for enabled,body in enumerate((original,trial)):
        old=Probes.samples(body,enabled,ground)
        new=diameters(body)
        for f in Probes.FRAMES:
            controls=[old[f,i] for i in range(16)]
            axial=sum(c[0]==c[1] for c in controls)
            hits=[sum(new[f,i][j].bit_count() for i in range(16)) for j in range(len(NAMES))]
            print("trial" if enabled else "stock",f,"axial",axial,"/16",
                  "FAIL" if axial!=16 else "PASS","oblique out of 64",dict(zip(NAMES,hits)))
            require(all(c[12] and 0<=c[13]<=.01 for c in controls),"lost or displaced capsule")
            if baseline is None:
                baseline=controls
            require(controls==baseline,"original measurements changed")
            if min(hits)<64:
                failed=True
                for i in range(16):
                    if min(new[f,i])!=15:
                        print("Missing direction, sample",i,dict(zip(NAMES,new[f,i])))
    require(not failed,"incomplete oblique coverage")
    print("Oblique directions only. Original axial and traversal gates remain separate.")


def check(control,active,ground=False):
    matching_run(control,active,timing=True)
    frames=[read(p,i,False,ground=ground,visual_only=True) for i,p in enumerate((control,active))]
    a,b=[{k:v for k,v in f.items() if k>=WARMUP} for f in frames]
    require(a.keys()==b.keys() and not pairs(a,b),"unequal route")
    logs=[p.read_text(encoding="utf-8-sig",errors="replace") for p in (control,active)]
    require(all("LogExit: Exiting." in data for data in logs),"incomplete exit")
    inspect_pair(*logs,ground)
    Probes.check(control,active,ground)


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("control",type=Path)
    ap.add_argument("active",type=Path)
    ap.add_argument("--ground",action="store_true")
    check(**vars(ap.parse_args()))
