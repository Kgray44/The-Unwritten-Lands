"""Compare original and slope-nursery walks. Envelope reach is not rendered coverage."""
import argparse
from collections import Counter
import json
import math
from pathlib import Path
import re

from CanopyReturn import depth, expect, need, read_walk

ORIGINAL = {113:111, 314:255, 114:232, 315:298}
SPECIES = ("fir","birch","pine","beech")
PREFIX = "41ef592e84629f47"


def registered(rows, enabled):
    stand, = rows("GROVE_STAND")
    expect(stand,active=int(enabled),prefix=PREFIX,original=sum(ORIGINAL.values()))
    need(re.fullmatch("[0-9a-f]{16}",stand["poses"]) and int(stand["poses"],16),"missing original poses")
    draws,offers,families,n = (int(stand[k]) for k in ("draws","offers","families","stems"))
    need(0<=families<=draws<=8922 and 2*families<=n<=6*families and n<=offers<=6*draws,
         "inconsistent slope families")
    if not enabled:
        need(draws==0,"growth during control")
    fringe, = rows("WOODLAND_FRINGE")
    expect(fringe,patches=397+families,candidates=1004+offers)
    need((fringe["ids"]!=PREFIX)==bool(n),"incorrect final membership")
    counts=Counter()
    additions=[]
    for root in rows("GROVE_ROOT"):
        form=int(root["form"])
        need(form in ORIGINAL and int(root["ordinal"])==ORIGINAL[form]+counts[form],"lost or repeated shoot")
        counts[form]+=1
        x,y,z=map(float,depth.numbers(root["xyz"],3))
        top,r=float(root["top"]),float(root["radius"])
        need(abs(x)<477 and abs(y)<477 and 3<=z<=79 and .576<=r<=.637 and 0<top<2.4,
             "invalid registered sapling")
        additions.append((form,x,y,z,top,r))
    need(len(additions)==n,"unobserved sapling")
    for (code,total),name in zip(ORIGINAL.items(),SPECIES):
        expect(fringe,**{name:total+counts[code]})
    return stand,fringe["ids"],additions


def read(path,enabled):
    cross,ready,stops,rows,pan=read_walk(path)
    expect(cross,treatment=0)
    data=Path(path).read_text(errors="replace")
    need(pan in (0,4) and "GROVE_STAND invalid" not in data and not rows("LL_CANOPY_FLOOR"),
         "unrelated treatment or lost registration")
    for tag in ("WOODLAND_FRINGE_READY","WOODLAND_NURSERY_READY","WOODLAND_BANK"):
        row,=rows(tag)
        expect(row,complete=1)
    need(data.index("WOODLAND_FRINGE_READY ")<data.index("LL_CROSS "),"late vegetation")
    depth.crossing_route().check_regions(data,bool(int(cross["reverse"])))
    groups=rows("O11_CANOPY")
    need(len(groups)==len({g["key"] for g in groups})==22 and sum(int(g["n"]) for g in groups)==8922 and
         all(g["read"]==g["n"] and g["same"]=="1" for g in groups),"lost adult display")
    for tag,key in (("WOODLAND_NURSERY","d350b4ec057a5a73"),("WILDWOOD_REGROWTH","eb451bc27edcead2"),
                    ("WOODLAND_MIDSTORY","bda509262bc5c533"),("WOODLAND_BANK","2feaeb3106566ccb")):
        row,=rows(tag)
        expect(row,ids=key)
    stand,final,roots=registered(rows,enabled)
    return dict(stand=stand,final=final,roots=roots,groups=groups,arm=cross["arm"],back=int(cross["reverse"]),
                eyes=rows("V15_VIEW"),deep=rows("DEEP_VIEW"),plots=rows("CANOPY_STOP"),ready=ready,stops=stops)


def reach(view,roots):
    # Full vertical cylinder from ground to registered static top. Do not
    # classify an occluded, wind-displaced or transparent shoot as a pixel hit.
    x,y,z=depth.numbers(view["xyz_cm"],3)*.01
    pitch,yaw=map(math.radians,depth.numbers(view["direction"],2))
    need(float(view["fov"])==90 and abs(pitch)<.25,"not a level first-person view")
    nearby=0
    bearings=set()
    for _,u,v,h,top,r in roots:
        dx,dy=u-x,v-y
        d=math.hypot(dx,dy)
        if d>20+r:
            continue
        nearby+=1
        for i in range(90):
            az=yaw+math.radians(i-44.5)
            along=dx*math.cos(az)+dy*math.sin(az)
            gap=r*r-(dx*math.sin(az)-dy*math.cos(az))**2
            if gap<0:
                continue
            lo=max(0.,along-math.sqrt(gap))
            hi=min(20.,along+math.sqrt(gap))
            low,high=sorted((z+lo*math.tan(pitch),z+hi*math.tan(pitch)))
            if lo<=hi and low<=h+top and high>=h:
                bearings.add(i)
    return dict(stop=int(view["stop"]),within20m=nearby,possibleOf90=len(bearings))


def compare(paths):
    walks=[read(p,i>=2) for i,p in enumerate(paths)]
    need(len(walks)==4,"control out/back followed by trial out/back")
    first=walks[0]
    for i,w in enumerate(walks):
        need(w["back"]==i%2 and all(first[k]==w[k] for k in ("arm","groups","ready")) and
             w["stand"]["poses"]==first["stand"]["poses"],"route, registration or capsule changed")
        need(all(w[k]==walks[i%2][k] for k in ("eyes","deep","plots","stops")),"different stop or aim")
        need(all(w[k]==walks[i//2*2][k] for k in ("stand","final","roots")),"different plants on return")
    return dict(arm=first["arm"],slope=walks[2]["stand"],
                potential=[[reach(view,w["roots"]) for view in w["eyes"]] for w in walks[2:]])


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("logs",nargs=4,type=Path)
    print(json.dumps(compare(cli.parse_args().logs),allow_nan=False))
