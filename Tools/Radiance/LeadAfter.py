"""RQ03. Measure disappearing leads on the locked 720p three-lamp board.

Use only the seated front view with retained survivors. The reference is
two flanks on the same board, not a clean background or an object mask.
"""
import argparse
import json
import math
from pathlib import Path
import re

import numpy as np
from PIL import Image

import LeadContinuity
import Motion

# Unjittered ring centres in 146L immediately before switch removal.
# Local tangents estimated from the installed image, frozen across arms.
# 19 stays in place. The vertical joint is independent of the wiring.
SPOTS = {15:(684.2768,303.31278,1,-1),16:(776.5371,309.31168,1,1),
         18:(768.18451,365.18564,.33,1),20:(787.24552,247.99117,1,-.31),
         19:(762.63651,443.24369,1,.48),0:(678.5,258.5,0,1)}
REMOVED = {15:("8.0","11.0"),16:("11.1","12.0"),18:("13.0","11.1"),20:("14.0","11.1")}
HELD = {17:("12.1","8.1"),19:("8.1","13.1"),21:("8.1","14.1")}


def contrast(im, spot):
    """Average five pixels along the line versus two parallels 3 px away."""
    x,y,a,b = spot
    along,across = np.arange(-2.,3.),np.array([-3.,0.,3.])[:,None]
    u = x-.5+(a*along-b*across)/math.hypot(a,b)
    v = y-.5+(b*along+a*across)/math.hypot(a,b)
    i,j = np.floor(u).astype(int),np.floor(v).astype(int)
    if i.min()<0 or j.min()<0 or i.max()+1>=im.width or j.max()+1>=im.height:
        raise ValueError("sample outside frame")
    dx,dy = (u-i)[:,:,None],(v-j)[:,:,None]
    rect = tuple(map(int,(i.min(),j.min(),i.max()+2,j.max()+2)))
    data = np.asarray(im.crop(rect),dtype=float)[:,:,:3]
    i,j = i-i.min(),j-j.min()
    top = (1-dx)*data[j,i]+dx*data[j,i+1]
    bottom = (1-dx)*data[j+1,i]+dx*data[j+1,i+1]
    left,line,right = ((1-dy)*top+dy*bottom).mean(axis=1)
    d = line-(left+right)*.5
    return float(d[0]-d[1]),float(d@[.2126,.7152,.0722])


def unique(text, name, field, frames):
    rows = {}
    for data in re.findall(rf"\b{name} ([^\r\n]+)",text):
        row = dict(re.findall(r"(\w+)=([^\s]+)",data))
        index = int(row[field])
        if index not in frames:
            continue
        if index in rows:
            raise ValueError(f"ambiguous {name} {index}")
        rows[index] = row
    if set(rows)!=set(frames):
        raise ValueError(f"incomplete {name}")
    return rows


def controls(text):
    model = LeadContinuity.board(text)
    _,delete,undo = model.frames
    if (model.installed != {**REMOVED,**HELD} or model.survivors!=HELD or
            not 12<=undo-delete<=240 or re.findall(r"RAD_STOP pending=(\d+)",text)!=["0"]):
        raise ValueError("need closed three-lamp review with a deletion hold")
    frames = range(delete-4,undo)
    views,points,gpu,buffers,_ = Motion.parse(text.splitlines())
    hosts = unique(text,"MOTION_HOST","f",frames)
    dt = unique(text,"MOTION_REQUEST","frame",frames)
    keys = [key for f,key in views if f in frames]
    if len(keys)!=len(frames) or len(set(keys))!=1 or not keys[0]:
        raise ValueError("one continuous game view required")
    key = keys[0]
    times,steps,jitter = [],[],[]
    bindings = set()
    setup = None
    for f in frames:
        v,h,b = views[f,key],hosts[f],buffers[f]
        cfg = Motion.configuration(v,b)
        if (not cfg["equal_pixels"] or cfg["output"]!=(1280,720) or
                v["primary"]!="0,0,1280,720" or v["output"]!="0,0,1280,720" or
                v["cut"]!="0" or h["view"]!="1" or v["hdr"]!="0" or v["hdrTarget"]!="0"):
            raise ValueError("need uncut 720p SDR Workshop")
        cfg.update({k:v[k] for k in ("method","scale","fov","historySamples","blurMax","iris",
                                     "evBias","format","gamut")})
        cfg.update(buffer_format=b["format"],yaw=h["yaw"],reduced=h["reduced"])
        if setup is not None and cfg!=setup:
            raise ValueError("view controls changed")
        setup = cfg
        times.append(Motion.numbers(v["time"],1)[0])
        steps.append(Motion.numbers(dt[f]["dt"],1)[0])
        jitter.append(Motion.numbers(v["jitter"],2))
        for i in model.installed:
            tag = f,key,f"Lead_{i}"
            point = points.get(tag)
            if i in REMOVED and f>=delete:
                if point:
                    raise ValueError("stale deleted wire")
                continue
            if not point or point["vertex"]!="48":
                raise ValueError("missing ring")
            xy = Motion.numbers(point["xy"],2)
            if i in SPOTS and math.dist(xy,SPOTS[i][:2])>.25:
                raise ValueError(f"shifted target {i} at {f}")
            if i in HELD:
                before = points[delete-1,key,tag[2]]
                if (before["gen"]!=point["gen"] or
                        math.dist(xy,Motion.numbers(before["xy"],2))>.5):
                    raise ValueError("survivor moved across the board")
            if f==delete-1 and i in SPOTS:
                bindings.add((point.get("uvRequest"),point.get("uvBound")))
                z = Motion.numbers(point["z"],1)[0]
                pixels = gpu.get(tag,{}).get("patch","").split("|")
                if len(pixels)!=9 or z<=0 or abs(Motion.numbers(pixels[4],3)[2]-z)>.8:
                    raise ValueError("unknown coverage before deletion")
    if min(steps)<=0 or min(np.diff(times))<=0:
        raise ValueError("invalid cadence")
    if len(bindings)!=1 or not bindings<={(None,None),("0","0"),("1","1")}:
        raise ValueError("partial or mixed material admission")
    switches = None
    if "RAD_WIRE_TSR " in text or "RAD_LIGHT " in text:
        rows = unique(text,"RAD_WIRE_TSR","f",frames)
        controls = ("flicker","resurrection","thin")
        states = {tuple(int(r[k]) for k in controls) for r in rows.values()}
        if len(states)!=1 or any(int(r["key"])!=key for r in rows.values()):
            raise ValueError("TSR controls or view changed")
        switches = dict(zip(controls,states.pop()))
        if set(switches.values())-{0,1} or "RAD_LIGHT " not in text:
            raise ValueError("missing colour or unknown TSR controls")
    return dict(delete=delete,undo=undo,setup=setup,jitter=jitter,steps=steps,bound=bindings.pop()[1],
                switches=switches,
                submission_ms=[round(1000*(t-times[3]),3) for t in times])


def paired_stripes(text,info,path):
    """Optional matched sites before post and in the final SDR image.

    Units differ. Interpret the decay within each stage independently.
    """
    import Exposure
    first = info["delete"]-4
    stats,rows = Exposure.analyse(text,first,info["undo"]-first,"wire")
    if stats["A"]["half_limit"] or stats["B"]["half_limit"]:
        raise ValueError("scene colour at half-float limit")
    result = []
    for row in rows:
        pair = dict(f=row["f"])
        with Image.open(path/f"Motion{row['f']:05}.png") as im:
            for label,(x,y) in zip("AB",Exposure.SITES["wire"]):
                data = np.asarray(im.crop((x-2,y-2,x+3,y+3)),dtype=float)[:,:,:3]
                codes = (data@[.2126,.7152,.0722]).ravel().tolist()
                pair[label] = dict(scene=row[label]["stripe"],
                                   output=Exposure.stripe(codes,label=="A"))
        result.append(pair)
    return result


def measure(root,run):
    if not re.fullmatch(r"[\w-]+",run):
        raise ValueError("need a capture ID")
    text = (root/"Evidence"/(run+".log")).read_text(encoding="utf-8-sig",errors="replace")
    info = controls(text)
    path = root/"Tests"/("BookRoute-"+run)/"Saved/Screenshots/WindowsEditor"
    values = {i:[] for i in SPOTS}
    for f in range(info["delete"]-4,info["undo"]):
        with Image.open(path/f"Motion{f:05}.png") as im:
            if im.size!=(1280,720) or im.mode not in ("RGB","RGBA") or im.format!="PNG":
                raise ValueError("unexpected capture format")
            for i,spot in SPOTS.items():
                values[i].append(contrast(im,spot))
    for i in REMOVED:
        sign = -1 if i==16 else 1
        if min(sign*c for c,_ in values[i][:4])<20:
            raise ValueError("wire colour or alignment differs")
    if min(c for c,_ in values[0])<15 or max(c for c,_ in values[19])>-20:
        raise ValueError("lost board or surviving blue wire control")
    stripes = paired_stripes(text,info,path) if "RAD_LIGHT " in text or "RAD_LIGHT_DROP" in text else None
    return dict(run=run,**info,contrast=values,stripes=stripes)


def compare(a,b):
    if any(a[k]!=b[k] for k in ("delete","undo","setup","jitter","steps")):
        raise ValueError("unmatched deletion, controls or sampling")
    if (a["switches"] is None)!=(b["switches"] is None):
        raise ValueError("unmatched probe controls")
    changes = int(a["bound"]!=b["bound"])
    if a["switches"] is not None:
        changes += sum(value!=b["switches"][k] for k,value in a["switches"].items())
    if changes>1:
        raise ValueError("multiple material or history changes")
    return {i:np.abs(np.array(a["contrast"][i][4:])-np.array(b["contrast"][i][4:])).max(axis=0).tolist()
            for i in SPOTS}


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("root",type=Path)
    cli.add_argument("control")
    cli.add_argument("trial")
    args = cli.parse_args()
    a,b = (measure(args.root,name) for name in (args.control,args.trial))
    print(json.dumps(dict(arms=[a,b],max_abs_difference=compare(a,b)),allow_nan=False))
