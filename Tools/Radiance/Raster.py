"""RQ01 follow-up. Distinguish a predicted desktop default from measured primary pixels."""
import argparse
from collections import Counter
import json
import math
from pathlib import Path
import re

import CapePair
import Motion


def predict(width,height):
    """Installed UE 5.9 stock desktop area curve. No override, budget or secondary scale."""
    if min(width,height)<=0:
        raise ValueError("invalid output")
    area=width*height
    # BaseEngine.ini Rendering.AutoScreenPercentage heights, in a 16:9 reference frame.
    (lo,a),(mid,b),(hi,c)=[(x*x*16/9,y*y*16/9) for x,y in ((720,720),(2160,1080),(4320,1440))]
    if area<lo:
        target=area*a/lo
    elif area<=mid:
        target=a+(area-lo)*(b-a)/(mid-lo)
    elif area<=hi:
        target=b+(area-mid)*(c-b)/(hi-mid)
    else:
        target=area*c/hi
    factor=math.sqrt(target/area)
    return math.ceil(width*factor),math.ceil(height*factor)


def error(x,y,scale):
    return math.hypot(*[(a-b)*z for a,b,z in zip(x,y,scale,strict=True)])


def route(text,frames):
    if re.findall(r"RAD_STOP pending=(\d+)",text)!=["0"]:
        raise ValueError("need closed review")
    views,points,gpu,buffers,drops=Motion.parse(text.splitlines())
    selected={f:(key,v) for (f,key),v in views.items() if f in frames}
    if drops or len(selected)!=len(frames) or sum(f in frames for f,k in views)!=len(frames):
        raise ValueError("need one complete view per frame")
    host=CapePair.records(text,"MOTION_HOST",frames)
    cloth=CapePair.records(text,"MOTION_CLOTH",frames)
    canopy=re.findall(r"WILDWOOD_CANOPY parents=(\d+) snapshot=([a-f0-9]+)",text)
    if len(canopy)!=1:
        raise ValueError("unknown forest")
    dims=set()
    settings=[]
    for f in frames:
        key,v=selected[f]
        h,c=host[f],cloth[f]
        buf=buffers.get(f)
        if not buf or not key or h["view"]!="0" or h["first"]!="0" or v["cut"]!="0":
            raise ValueError(f"missing rear game view at {f}")
        cfg=Motion.configuration(v,buf)
        primary=tuple(map(int,v["primary"].split(",")))
        output=tuple(map(int,v["output"].split(",")))
        if (primary[:2]!=(0,0) or output[:2]!=(0,0) or v["dynamic"] not in ("0","1")
                or cfg["secondary"]!=cfg["output"] or cfg["buffer"]!=cfg["output"]
                or Motion.numbers(v["target"],2)!=cfg["output"]
                or any(float(v[k])!=1 for k in ("scale","overscan","crop"))):
            raise ValueError("require uncropped fixed primary with native output chain")
        dims.add((key,primary[2:],output[2:]))
        settings.append((tuple(h[k] for k in CapePair.HOST),
                         tuple(v[k] for k in CapePair.VIEW if k not in ("primary","jitter")),
                         tuple(c[k] for k in ("wx","wy","wet","pack","reset")),buf["format"]))
    if len(dims)!=1:
        raise ValueError("primary size or stable view changed")
    key,primary,output=dims.pop()
    scale=tuple(o/p for p,o in zip(primary,output))
    states=Counter()
    usage=Counter()
    seen=set()
    errors=[]
    prior={}
    breaks={}
    # The RQ01Stop route releases W without reversing. Keep the same time
    # bins for both and expose the actual observed velocity in each.
    def phase_of(f):
        return "wind" if f<1050 else "forward" if f<1091 else "transition" if f<1136 else "stop"
    phases={phase_of(f):Counter() for f in frames}
    by_phase={key:[] for key in phases}
    along={key:[] for key in phases}
    yaw=math.radians(Motion.numbers(host[frames[0]]["yaw"],1)[0])
    for f in frames:
        dx,dy=(Motion.numbers(host[f][k],1)[0] for k in ("vx","vy"))
        along[phase_of(f)].append(dx*math.cos(yaw)+dy*math.sin(yaw))
    for r in Motion.observations(views,points,gpu):
        f=r["f"]
        if f not in frames or not r["tag"].startswith("Hem"):
            continue
        name,who=r["tag"].rsplit("_",1)
        evidence=r.get("submission",{})
        if (who!=cloth[f]["id"] or (f,name) in seen or not evidence.get("requested")
                or int(points[f,key,r["tag"]]["vertex"])!=CapePair.TAGS.get(name)):
            raise ValueError("missing or ambiguous cape trial")
        seen.add((f,name))
        phase=phases[phase_of(f)]
        phase["tracked"]+=1
        visible="depth_error" in r and abs(r["depth_error"])<=1.5
        if visible:
            phase["depth_agrees"]+=1
        elif r.get("depth_error",0)<-20:
            patch=gpu[f,key,r["tag"]]["patch"].split("|")
            if Motion.numbers(patch[4],3)[2]>0:
                phase["foreground_20cm"]+=1
        prev=prior.get(r["tag"])
        if evidence["state"]=="interrupted":
            phase["interrupted"]+=1
            # Never restore pairing here. This distance is a warning for
            # manual review, not an error measurement with valid history.
            warning=None
            if visible and prev and prev["f"]==f-1 and abs(prev.get("depth_error",math.inf))<=1.5:
                px=gpu[f,key,r["tag"]]["patch"].split("|")[4]
                measured=Motion.decode(*Motion.numbers(px,3)[:2],*primary)
                if measured is not None:
                    distance=tuple(c-p for c,p in zip(r["xy"],prev["xy"]))
                    warning=error(distance,measured,scale)
            breaks.setdefault(f,{})[name]=warning
        prior[r["tag"]]=r
        states[evidence["state"]]+=1
        if evidence["state"]!="matched":
            usage["unmatched"]+=1
        elif error(r["full"],r["rigid"],scale)<.5:
            usage["under_half_output_pixel"]+=1
        elif r["status"]!="vector":
            usage[r["status"]]+=1
        else:
            usage["vector"]+=1
            phase["vector"]+=1
            errors.append(error(r["full"],r["measured"],scale))
            by_phase[phase_of(f)].append(errors[-1])
    if len(seen)!=len(frames)*len(CapePair.TAGS):
        raise ValueError("need all three hem points")
    summary=dict(primary=primary,output=output,stock_prediction=predict(*output),
                 input_area_ratio=math.prod(primary)/math.prod(output),states=states,usage=usage,
                 residual_output_px=Motion.quantiles(errors),phases={
                     label:dict(stats,along_cm_s=(min(along[label]),max(along[label])),
                                residual_output_px=Motion.quantiles(by_phase[label]))
                     for label,stats in phases.items()},
                 interrupted_review_only_px=breaks)
    return summary,(canopy,settings),[Motion.numbers(cloth[f]["gust"],1)[0] for f in frames]


def compare(auto,native,frames):
    a,x,g=route(auto,frames)
    b,y,h=route(native,frames)
    if x!=y or a["output"]!=b["output"]:
        raise ValueError("different rendered controls or route")
    if a["primary"]!=a["stock_prediction"] or a["primary"]==a["output"] or b["primary"]!=b["output"]:
        raise ValueError("expected stock-compatible upscaling and actual full input")
    return dict(frames=len(frames),scaled=a,native=b,
                gust_abs_delta=Motion.quantiles([abs(j-k) for j,k in zip(g,h)]))


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log",type=Path,help="one trial log or the scaled arm of a pair")
    cli.add_argument("full",type=Path,nargs="?",help="optional full-resolution trial on the same route")
    cli.add_argument("--first",type=int,default=958)
    cli.add_argument("--last",type=int,default=1245)
    args=cli.parse_args()
    if not 0<args.first<args.last:
        cli.error("choose a positive frame interval")
    window=range(args.first,args.last+1)
    text=args.log.read_text(encoding="utf-8-sig",errors="replace")
    if args.full:
        result=compare(text,args.full.read_text(encoding="utf-8-sig",errors="replace"),window)
    else:
        result=route(text,window)[0]
    print(json.dumps(result,indent=2,allow_nan=False))
