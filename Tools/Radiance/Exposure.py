"""RQ04/05 fixed-screen probes. Read pre-exposed RGB half words as scene-relative values."""
import argparse
import json
import math
from pathlib import Path
import re
import statistics
import struct

import Motion

SITES={"hold19":((77,340),(747,342)), "wet21":((1049,119),(1076,167)),
       "wire":((768,365),(787,247))}


def stripe(y, vertical):
    """Three central pixels against parallel flanks two pixels away."""
    if len(y)!=25 or not all(map(math.isfinite,y)):
        raise ValueError("invalid stripe")
    along,across = (5,1) if vertical else (1,5)
    def line(offset):
        return statistics.mean(y[12+offset*across+j*along] for j in (-1,0,1))
    background=(line(-2)+line(2))*.5
    return dict(delta=line(0)-background,flanks=background)


def tile(data, pre, wire=None):
    if not math.isfinite(pre) or pre<=0 or not re.fullmatch("[0-9a-fA-F]{300}",data):
        raise ValueError("invalid pre-exposure or tile")
    rgb=struct.unpack(">75e",bytes.fromhex(data))
    if not all(map(math.isfinite,rgb)):
        raise ValueError("nonfinite half")
    # Project default linear sRGB / Rec.709 primaries only. Retain negative
    # values and report half-range endpoints. Never normalize by the brightest site.
    y=[(.2126*r+.7152*g+.0722*b)/pre for r,g,b in zip(rgb[::3],rgb[1::3],rgb[2::3])]
    median=statistics.median(y)
    result=dict(centre=y[12],median=median,spread=statistics.median(abs(x-median) for x in y),
                peak=max(y),rgb_peak=max(rgb)/pre,negative=sum(c<0 for c in rgb),
                half_limit=sum(abs(c)==65504 for c in rgb))
    if wire is not None:
        result["stripe"]=stripe(y,wire=="A")
    return result


def centre(pair, rect):
    x,y,w,h=rect
    return (x+(2*pair[0]+1)*w//2560, y+(2*pair[1]+1)*h//1440)


def analyse(text,first,count,site,eye_only=False):
    if first<1 or not 1<=count<=512 or re.findall(r"RAD_STOP pending=(\d+)",text)!=["0"]:
        raise ValueError("need a closed review and 1–512 positive frames")
    frames=range(first,first+count)
    views,_,_,buffers,_=Motion.parse(text.splitlines())
    reads={}
    if not eye_only:
        if "RAD_LIGHT_DROP" in text:
            raise ValueError("incomplete light review")
        for body in re.findall(r"\bRAD_LIGHT ([^\r\n]+)",text):
            row=dict(t.split("=",1) for t in body.split())
            f=int(row["f"])
            if f in reads:
                raise ValueError("ambiguous light sample")
            reads[f]=row
        if set(reads)!=set(frames):
            raise ValueError("light interval differs or is incomplete")
    by_frame={f:(key,v) for (f,key),v in views.items() if f in frames}
    if len(by_frame)!=count or sum(f in frames for f,k in views)!=count:
        raise ValueError("need one view per requested frame")
    setup=set()
    samples=[]
    for f in frames:
        key,v=by_frame[f]
        b=buffers.get(f)
        if not key or v["cut"]!="0" or not b:
            raise ValueError(f"view gap at {f}")
        cfg=Motion.configuration(v,b)
        rect=tuple(map(int,v["primary"].split(",")))
        setup.add((key,rect,v["secondary"],v["output"],v["target"],b["size"],b["format"],
                   v["fov"],v["evBias"],v["aa"],v["format"],v["gamut"],v["dynamic"],v["crop"],v["overscan"]))
        exposure=Motion.numbers(v["exposure"],1)[0]
        if exposure<=0:
            raise ValueError("bad adaptation")
        s=dict(f=f,exposure=exposure,average_scene=Motion.numbers(v["luminance"],1)[0])
        if not eye_only:
            p=reads[f]
            if site=="wire" and (rect!=(0,0,1280,720) or not cfg["equal_pixels"] or
                                 v["output"]!="0,0,1280,720"):
                raise ValueError("board needs 720p at every stage")
            if int(p["key"])!=key:
                raise ValueError("wrong light view")
            s.update(eye=Motion.numbers(p["eye"],3),aim=Motion.numbers(p["aim"],3),pre=float(p["pre"]))
            for label,xy in zip("AB",SITES[site]):
                if tuple(map(int,p[label.lower()].split(",")))!=centre(xy,rect):
                    raise ValueError("site differs")
                s[label]=tile(p["rgb"+label],s["pre"],label if site=="wire" else None)
        samples.append(s)
    if len(setup)!=1:
        raise ValueError("view controls changed, split the interval")
    def stops(values):
        if min(values)<=0:
            return None
        logs=list(map(math.log2,values))
        return dict(span=max(logs)-min(logs),step=Motion.quantiles([abs(y-x) for x,y in zip(logs,logs[1:])]))
    result=dict(first=first,count=count,view=cfg,eye_gain_stops=stops([x["exposure"] for x in samples]))
    if not eye_only:
        result["sites"]=site
        result["fixed_pose"]=len({(s["eye"],s["aim"]) for s in samples})==1
        if site=="wire" and not result["fixed_pose"]:
            raise ValueError("board pose changed")
        result["pre_stops"]=stops([x["pre"] for x in samples])
        for label in "AB":
            tiles=[s[label] for s in samples]
            result[label]=dict(centre_stops=stops([x["centre"] for x in tiles]),
                               median_stops=stops([x["median"] for x in tiles]),
                               peak=max(x["peak"] for x in tiles),rgb_peak=max(x["rgb_peak"] for x in tiles),
                               negative=sum(x["negative"] for x in tiles),half_limit=sum(x["half_limit"] for x in tiles))
    return result,samples


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log",type=Path)
    cli.add_argument("first",type=int)
    cli.add_argument("count",type=int)
    cli.add_argument("--site",choices=SITES,default="hold19")
    cli.add_argument("--eye-only",action="store_true",help="legacy gain only, no light or display inference")
    cli.add_argument("--rows",action="store_true")
    args=cli.parse_args()
    summary,rows=analyse(args.log.read_text(encoding="utf-8-sig",errors="replace"),
                         args.first,args.count,args.site,args.eye_only)
    print(json.dumps(rows if args.rows else summary,indent=2,allow_nan=False))
