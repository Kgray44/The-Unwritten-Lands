"""Read a closed private RAD_SCALE session and group consecutive measured scale states."""
import argparse
import json
import math
from pathlib import Path
import re

import Motion
import Raster

FIELDS="group groupBy screen screenBy mode base multiplier low high thin foliage range flicker keep".split()


def inspect(view,buf,row):
    cfg=Motion.configuration(view,buf)
    data={name:Motion.numbers(row[name],1)[0] for name in FIELDS}
    primary=tuple(map(int,view["primary"].split(",")))
    output=tuple(map(int,view["output"].split(",")))
    size=output[2:]
    screen=data["screen"]
    supported=(primary[:2]==output[:2]==(0,0) and cfg["secondary"]==cfg["output"]==cfg["buffer"]
               and Motion.numbers(view["target"],2)==size and view["dynamic"] in ("0","1")
               and all(float(view[k])==1 for k in ("scale","crop","overscan"))
               and data["low"]==data["high"]==0 and screen!=-9999)
    expected=None
    if supported and screen in (75,85,100):
        expected=tuple(math.ceil(n*screen/100) for n in size)
    elif supported and screen==0 and data["mode"]==data["multiplier"]==1:
        expected=Raster.predict(*size)
    intent="unresolved"
    if min(data["groupBy"],data["screenBy"])>=0 and data["group"]!=-9999 and screen!=-9999:
        if max(data["groupBy"],data["screenBy"])>2:
            intent="override"
        elif data["group"]!=screen:
            intent="different_requests"
        elif expected:
            intent="fixed" if screen>0 else "auto"
    thin=None
    if (view["aa"]=="4" and data["thin"]!=-9999 and data["foliage"]!=-9999):
        thin=data["thin"]>0 or (data["thin"]==0 and data["foliage"]!=0)
    return dict(controls=data,intent=intent,primary=primary,output=output,secondary=cfg["secondary"],
                buffer=cfg["buffer"],expected=expected,
                matches_prediction=expected==primary[2:] if expected else None,
                equal_pixels=cfg["equal_pixels"],dynamic=view["dynamic"],aa=view["aa"],
                thin_requested=thin)


def intervals(text,first,last):
    if not 0<first<=last or last-first>=3200 or re.findall(r"RAD_STOP pending=(\d+)",text)!=["0"]:
        raise ValueError("require a closed review and positive bounded interval")
    frames=range(first,last+1)
    views,_,_,buffers,_=Motion.parse(text.splitlines())
    records={}
    for body in re.findall(r"\bRAD_SCALE ([^\r\n]+)",text):
        items=[item.split("=",1) for item in body.split()]
        rec=dict(items)
        if len(rec)!=len(items) or any(k not in rec for k in ["f",*FIELDS]):
            raise ValueError("partial or ambiguous controls")
        f=int(rec["f"])
        if f in records:
            raise ValueError("duplicate scale record")
        records[f]=rec
    selected=sorted((f,k,v) for (f,k),v in views.items() if f in frames)
    if [f for f,k,v in selected]!=list(frames):
        raise ValueError("need one view per frame")
    out=[]
    for f,k,v in selected:
        if not k or f not in records or f not in buffers:
            raise ValueError(f"missing family, controls or buffer at {f}")
        state=inspect(v,buffers[f],records[f])
        if not out or state!=out[-1]["state"] or k!=out[-1]["key"] or v["cut"]!="0":
            out.append(dict(first=f,last=f,key=k,state=state))
        else:
            out[-1]["last"]=f
    return out


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log",type=Path)
    cli.add_argument("first",type=int)
    cli.add_argument("last",type=int)
    args=cli.parse_args()
    text=args.log.read_text(encoding="utf-8-sig",errors="replace")
    print(json.dumps(intervals(text,args.first,args.last),indent=2,allow_nan=False))
