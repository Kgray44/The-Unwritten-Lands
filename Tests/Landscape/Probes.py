"""Check physical grove probes in paired private timing walks.

The logged indices refer to one source HISM only. They are never world keys.
A matching failure on both walks is still a failure.
"""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
from Compare import contact, require
from GroundAudit import planting

SOURCE=re.compile(r"LANDSCAPE source frame=(\d+) count=(\d+) visible=(\d) visibility=(\d) pawn=(\d)")
PROBE=re.compile(r"LANDSCAPE probe frame=(\d+) sample=(\d+) target=(\d+) world=(-?\d+) pawn=(-?\d+) "
                 r"wide=(-?\d+) component=(-?\d+) body=(-?\d+) item=(-?\d+) start=(\d) "
                 r"world_cm=([\d.]+) direct_cm=([\d.]+)")
STEM=re.compile(r"LANDSCAPE stem frame=(\d+) sample=(\d+) simple=(-?\d+) reverse=(-?\d+) "
                r"sweep=(\d) shift_cm=(-?[\d.]+) complex_default=(\d)")
ALIGN=re.compile(r"LANDSCAPE alignment source=(\d+) submitted=(\d+) aligned=(\d+) max_cm=([\d.]+) ms=([\d.]+)")
FRAMES=(26,365)


def samples(body,active,ground=False):
    require("LANDSCAPE ambiguous stock" not in body,"ambiguous physical source")
    headers=[tuple(map(int,r)) for r in SOURCE.findall(body)]
    require(len(headers)==2,"missing or duplicate source")
    count=headers[0][1]
    require(count>=16 and headers==[(26,count,1,1,1),(365,count,1-int(active and not ground),1,1)],
            "contact channels, source count or visibility")
    if ground:
        require("LANDSCAPE swap" not in body and "LANDSCAPE alignment" not in body,
                "unexpected forest replacement")
        if active:
            require(planting(body)[0]==count,"original trunk count")
        else:
            require("LANDSCAPE layer" not in body and "LANDSCAPE batch=" not in body,
                    "unexpected planting on control")
    elif active:
        change=re.findall(r"LANDSCAPE swap frame=(\d+)",body)
        require(len(change)==1 and 26<int(change[0])<365,"warmup samples do not bracket canopy")
        pose=ALIGN.findall(body)
        require(len(pose)==1 and tuple(map(int,pose[0][:3]))==(count,)*3 and
                0<=float(pose[0][3])<=.01,"artist transform mismatch")
        print("Aligned",count,"stems, maximum displacement",pose[0][3],"cm")
    stems=STEM.findall(body)
    require(len(stems)==32,"missing or duplicate simple query")
    rows=PROBE.findall(body)
    require(len(rows)==32,"missing or duplicate probe")
    result={}
    for index,row in enumerate(rows):
        frame,sample,target,*values=map(int,row[:10])
        require((frame,sample)==(FRAMES[index//16],index%16) and target==sample*count//16,
                "unexpected target")
        world,pawn,wide,component,valid,item,inside=values
        require(all(-3<=v<count for v in (world,pawn,wide,item)) and -4<=component<count
                and valid in (-1,0,1) and inside in (0,1),"bad response")
        sf,ss,forward,reverse,sweep,shift,complexity=stems[index]
        require((frame,sample)==(int(sf),int(ss)) and complexity=="1","unexpected default query")
        result[frame,sample]=(target,*values,*(float(x) for x in row[10:]),
                              int(forward),int(reverse),int(sweep),float(shift))
    return result


def check(control,active,ground=False):
    reference=None
    failed=False
    for name,path in (("original",control),("trial",active)):
        body=path.read_text(encoding="utf-8-sig",errors="replace")
        enabled=int(name=="trial")
        require(f"LANDSCAPE walk END active={enabled} ready={enabled}" in body and
                "GENESIS_REVIEW YIELD" not in body,"interrupted or incomplete")
        rows=samples(body,enabled,ground)
        if enabled:
            hits=contact(body,ground)
            print("Existing trial audit",hits,"of 16")
            failed |= hits!=16
        for frame in FRAMES:
            data=[rows[frame,i] for i in range(16)]
            totals=[sum(r[col]==r[0] for r in data) for col in (1,2,3)]
            direct=sum(r[5]==1 for r in data)
            simple=sum(r[10]==r[0] and r[11]==r[0] for r in data)
            moved=sum(not (0.<=r[13]<=.01) for r in data)
            swept=sum(r[12]==1 for r in data)
            print(name,frame,"simple both directions",simple,"walker sweep",swept,"missing or shifted bodies",moved)
            failed |= simple!=16 or moved!=0 or swept!=16
            delta=[] if reference is None else [i for i,row in enumerate(data) if row!=reference[i]]
            print(name,frame,"world / pawn / wide",*totals,"direct",direct,"different from first",delta)
            for i,r in enumerate(data):
                if r[1]!=r[0] or r[2]!=r[0] or r[5]!=1 or r[10]!=r[0] or r[11]!=r[0] or r[12]!=1 or not (0.<=r[13]<=.01):
                    print(" sample",i,"target world pawn wide component body item inside world_cm direct_cm simple reverse sweep shift_cm",*r)
            if reference is None:
                reference=data
            failed |= totals[0]!=16 or totals[1]!=16 or direct!=16 or bool(delta)
    require(not failed,"physical grove contact or repeatability failed")


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--ground",action="store_true")
    ap.add_argument("control",type=Path)
    ap.add_argument("active",type=Path)
    check(**vars(ap.parse_args()))
