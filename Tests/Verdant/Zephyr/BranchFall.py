"""Use BankDrift.py's fixed route plus -ZephyrBranch. Add -ZephyrBankFall
for the edge-first treatment only. Require one complete crown-to-stream
passage from a registered bank tree within the fixed Boil hold.
--framed additionally requires continuous submitted fans across
impact. Neither establishes unoccluded pixels or deformed crown position.
"""
import argparse
import math
from pathlib import Path
import re

from BankDrift import inspect, need, vector


def profiles():
    header=Path(__file__).resolve().parents[3]/"Source/UnwrittenLands/Verdant/Arbor/ShedPoints.h"
    result={}
    for code,model,points in re.findall(r'\{(\d+),"([^"]+)",\{(.+)\}\}',header.read_text()):
        seats=[vector(p,3) for p in re.findall(r"\{([^{}]+)\}",points)]
        need(len(seats)==4 and (int(code),model) not in result,"seat table")
        result[int(code),model]=seats
    return result


def crown(row,kind,table):
    form,seat=int(row["form"]),int(row["seat"])
    need(1<=seat<=4 and 0<=int(row["row"])<9030 and
         (form//100,kind) in ((2,0),(3,1)),"wrong tree or seat")
    x,y,z,scale,yaw=vector(row["tree"],5)
    need(0<scale<4,"scale")
    a,b,c=table[form,row["mesh"]][seat-1]
    u,v=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
    point=vector(row["xyz"],3)
    expect=(x+scale*(a*u-b*v),y+scale*(a*v+b*u),z+scale*c)
    need(math.dist(point,expect)<1.e-6,"wrong crown origin")
    return point


def read(text,trial,framed=False):
    left,right=re.finditer(r"REGION_EYE digest=845b1ddb detached=1 xyz=.+",text)
    table=profiles()
    trees={}
    for raw in re.findall(r"WOODLAND_RIVER_SITE (.+)",text):
        site=dict(p.split("=",1) for p in raw.split() if "=" in p)
        trees[int(site["id"])]=(int(site["form"]),vector(site["xyz"],3))
    active={}
    tracks=[]
    for match in re.finditer(r"LogTemp: Display: ZEPHYR_(CROWN|FALL|BRANCH_VIEW|INCOMING) (.+)",text):
        tag,raw=match.groups()
        fields=[p.split("=",1) for p in raw.split()]
        row=dict(fields)
        need(len(row)==len(fields),"duplicate field")
        tick,slot,parent,kind=map(int,(row["tick"],row["slot"],row["parent"],row["kind"]))
        need(0<=slot<24 and 0<parent<2**64 and tick>0,"bad identity")
        if tag=="INCOMING":
            active.pop(slot,None)
            continue
        if tag=="CROWN":
            point=crown(row,kind,table)
            if parent in trees:
                code,root=trees[parent]
                need(code==int(row["form"]) and math.dist(root,vector(row["tree"],5)[:3])<.0001,
                     "wrong registered bank tree")
            track=dict(parent=parent,kind=kind,slot=slot,origin=point,start=tick,release_line=match.start(),
                       mesh=row["mesh"],seat=int(row["seat"]),samples=[],view=set())
            active[slot]=track
            tracks.append(track)
            continue
        track=active[slot]
        samples=track["samples"]
        need((parent,kind)==(track["parent"],track["kind"]) and
             abs(float(row["age"])-(tick-track["start"]+1)/24)<.0001,"stale leaf")
        if tag=="BRANCH_VIEW":
            need(tick==track["start"]+len(samples)-1 and samples and tick not in track["view"]
                 and .01<=float(row["scale"])<=1,"unmatched projection")
            if samples[-1][0]==2:
                need(abs(float(row["low_mm"]))<.0001,"fan crosses tangent")
            track["view"].add(tick)
            continue
        prior,phase=int(row["prior"]),int(row["phase"])
        need(tick==track["start"]+len(samples) and phase in (0,1,2) and
             prior==(samples[-1][0] if samples else 0),"missing step or wrong phase")
        xyz=vector(row["xyz"],3)
        incoming=vector(row["incoming"],3)
        prev=samples[-1][1] if samples else track["origin"]
        need(math.dist(incoming,prev)<.5 and xyz[:2]==incoming[:2],"jump")
        creek=row["creek"]=="1"
        height,depth=float(row["height"]),float(row["depth"])
        velocity=vector(row["velocity"],2)
        if prior==2:
            need(math.dist(incoming[:2],tuple(a+b/24 for a,b in zip(prev,samples[-1][2])))<.000002,
                 "lost current")
        if phase==2:
            need(abs(xyz[2]-height-.005)<.000001 and depth>0 and
                 velocity==vector(row["current"],2),"bad float")
        if phase==0:
            need(xyz==incoming and xyz[2]>height,"bad air")
        folded=int(row["fold"])
        need(folded in (0,1) and (not folded or trial and creek and phase==2 and depth>.0025),
             "unexpected fold")
        samples.append((phase,xyz,velocity,creek,depth,folded,match.end()))
    results=[]
    for track in tracks:
        rows=track["samples"]
        need(rows,"empty crown")
        i=next((j for j,r in enumerate(rows) if r[0]!=0),len(rows))
        if i<12 or len(rows)<i+13 or track["origin"][2]-rows[i][1][2]<.5:
            continue
        if track["parent"] not in trees or not left.end()<track["release_line"]<rows[i+12][6]<right.start():
            continue
        wet=rows[i:i+13]
        if wet[0][4]<=.005 or any(r[0]!=2 or not r[3] or r[4]<=.0025 for r in wet):
            continue
        need([r[5] for r in wet]==[int(trial and j<5) for j in range(13)],"fold duration")
        travel=math.dist(wet[0][1][:2],wet[-1][1][:2])
        if travel<.05:
            continue
        tick=track["start"]+i
        visible=sum(n in track["view"] for n in range(tick-5,tick+13))
        if framed and visible!=18:
            continue
        results.append(dict(parent=track["parent"],bank=track["parent"] in trees,
                            mesh=track["mesh"],seat=track["seat"],slot=track["slot"],
                            released=track["start"],contact=tick,projected=visible,
                            drift_cm=round(travel*100,2)))
    need(results,"no complete branch fall meeting the requested conditions")
    return results


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    p.add_argument("--trial",action="store_true")
    p.add_argument("--framed",action="store_true")
    p.add_argument("--film",type=int)
    a=p.parse_args()
    data=a.log.read_text(encoding="utf8")
    inspect(data,False,a.film)
    cmd,=re.findall(r"LogInit: Command Line: (.+)",data)
    need("-ZephyrBranch" in cmd.split() and ("-ZephyrBankFall" in cmd.split())==a.trial,"wrong branch arm")
    print(read(data,a.trial,a.framed))
