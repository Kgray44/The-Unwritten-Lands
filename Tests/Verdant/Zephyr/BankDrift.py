"""Riverbank. Use the BankReturn --menu flags at 24 Hz for 3420 frames.
Add -WildwoodReachReview -ZephyrAudit -ZephyrSight. For the previous source
and transport use -ZephyrOldBank only on the control. The walk and dry save
precede the detached 60 second Boil reach. Use --film 2746 on both the
generator and checker for the Drift153C crossing. Inspect actual frames
separately. Projected submissions do not prove
occlusion, a specific carrier's journey before entry or visible pixels.
"""
import argparse
import math
from pathlib import Path
import re
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Landscape"))
import BankReturn as bank
from BankReturn import need, vector


def route(start=None):
    events = {1800:"Boil", 1860:"ReadEye", 3300:"ReadEye", 3330:"Resume"}
    shots=set(range(1880,3300,96))
    if start is not None:
        need(1861<=start<=3276,"film outside hold")
        shots.update(range(start,start+24))
    return bank.commands(True) + "," + ",".join(
        f"{n}:Genesis.BookRoute {events[n]}" if n in events else f"{n}:Shot"
        for n in sorted([*events, *shots]))


def trace(segment, trees, control, start=None):
    born, seen = {}, set()
    recent = {}
    crossing = {}
    pins = releases = longest = 0
    for name, raw in re.findall(r"LogTemp: Display: ZEPHYR_(INCOMING|BANK|STRAND) (.+)",segment):
        pairs=[a.split("=",1) for a in raw.split()]
        row=dict(pairs)
        need(len(row)==len(pairs),"duplicate field")
        tick=int(row["tick"])
        parent=int(row["parent"])
        kind=int(row["kind"])
        need(0<parent<2**64 and 0<=kind<=4 and tick>0,"bad identity")
        x,y=vector(row["xy"],2)
        if name=="STRAND":
            current=vector(row["current"],2)
            velocity=vector(row["velocity"],2)
            pinned=int(row["pinned"])
            depth=float(row["depth_mm"])
            floor=5 if kind==4 else 2.5
            need(not control and pinned in (0,1) and math.isfinite(depth) and depth>0,"bad support")
            if pinned:
                need(depth<=floor+.00001 and velocity==(0.,0.),"sliding in a film")
                pins+=1
            else:
                need(depth>=floor*1.18-.00001 and current==velocity,"wrong lift or current")
                releases+=1
            continue
        slot=int(row["slot"])
        need(0<=slot<24,"slot")
        if name=="INCOMING":
            u,v=vector(row["current"],2)
            speed=math.hypot(u,v)
            need(speed>=.09999 and (slot not in born or born[slot][0]<tick),"duplicate or slack")
            born[slot]=(tick,parent,kind)
            recent.pop(slot,None)
            if parent in trees and not control:
                px,py,form=trees[parent]
                along=((x-px)*u+(y-py)*v)/speed
                side=abs((x-px)*v-(y-py)*u)/speed
                need(.998<=along<=11.002 and .498<=side<=9.002,"wrong bank")
                need(kind==4 or (form//100==2 and kind in (0,3)) or
                     (form//100==3 and kind==1),"wrong parent species")
            continue
        if slot not in born:
            continue  # already in the water on arrival
        first,source,material=born[slot]
        age=float(row["age"])
        need((source,material)==(parent,kind) and
             abs(age-(tick-first+1)/24)<.001,"stale slot or missing birth")
        if row["floating"]!="1" or parent not in trees:
            continue
        seen.add(parent)
        if start is not None and kind in (0,1):
            crossing.setdefault((first,parent,kind,slot),{})[tick]=(x,y)
        last,run=recent.get(slot,(0,0))
        need(tick>last,"duplicate projected tick")
        run=run+1 if tick==last+1 else 1
        longest=max(longest,run)
        recent[slot]=(tick,run)
    if not control:
        need(longest>=3,"no sustained new bank source in view")
    result=dict(projected_parents=sorted(seen),longest=longest,pins=pins,releases=releases)
    if start is not None:
        # CSV frame 0 precedes the first world tick. Confirm the alignment
        # at every exposure instead of relying on that offset alone.
        stamps=re.findall(r'\[ *([0-9]+)\]LogCsvProfiler: Display: CSVEvent \"CsvExecCommand : Shot\" \[Frame (\d+)\]',segment)
        film=[int(n) for t,n in stamps if start<=int(n)<start+24 and (int(n)+1)%1000==int(t)]
        need(film==list(range(start,start+24)),"incomplete film")
        for (_,parent,kind,slot),rows in crossing.items():
            if all(n+1 in rows for n in film):
                points=[rows[n+1] for n in film]
                travel=math.dist(points[0],points[-1])
                if travel>.10 and all(0<math.dist(a,b)<.25 for a,b in zip(points,points[1:])):
                    result["crossing"]=dict(parent=parent,kind=kind,slot=slot,metres=round(travel,4))
                    return result
        raise ValueError("no continuous moving leaf over film")
    return result


def visit(text,control,start=None):
    bank.read(text,True)
    cmd,=re.findall(r"LogInit: Command Line: (.+)",text)
    need(("-ZephyrOldBank" in cmd.split())==control and
         {"-ZephyrAudit","-ZephyrSight","-WildwoodReachReview"}<=set(cmd.split()),"wrong treatment")
    events=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',text)
    need(",".join(f"{n}:{name}" for name,n in events)==route(start),"changed commands")
    need("REGION_WATER site=Boil " in text,"no wake")
    eyes=list(re.finditer(r"REGION_EYE digest=845b1ddb detached=1 xyz=(.+)",text))
    need(len(eyes)==2 and eyes[0][1]==eyes[1][1],"changed camera")
    segment=text[eyes[0].end():eyes[1].start()]
    frames=re.findall(r"WOODLAND_DRIFT parents=(\d+) emitted=(\d+) contacts=(\d+) alive=(\d+)",segment)
    need(abs(len(frames)-1440)<=1 and all(int(a)<=432 and int(b)<=2 and int(c)<=25 and int(d)<=24
         for a,b,c,d in frames),"drift budget")
    trees={}
    for raw in re.findall(r"WOODLAND_RIVER_SITE (.+)",text):
        row=dict(a.split("=",1) for a in raw.split() if "=" in a)
        trees[int(row["id"])]=(*vector(row["xyz"],3)[:2],int(row["form"]))
    return segment,trees


def inspect(text,control,start=None):
    segment,trees=visit(text,control,start)
    return trace(segment,trees,control,start)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check",type=Path)
    parser.add_argument("--control",action="store_true")
    parser.add_argument("--film",type=int,help="first CSV frame of a one-second leaf crossing")
    args=parser.parse_args()
    print(inspect(args.check.read_text(encoding="utf8"),args.control,args.film) if args.check else route(args.film))
