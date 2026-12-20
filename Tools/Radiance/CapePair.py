"""Compare RQ01 deformation error against each run's own projected trajectory.
Use after Core's RadianceWalk route validation. No pixelwise A/B inference.
"""
import argparse
from collections import Counter
import json
import math
from pathlib import Path
import re

import Motion

TAGS = {"Hem":430,"HemInner":409,"HemRight":440}
HOST = "view trial saved reduced requested weight first kit vx vy yaw".split()
VIEW = ("primary secondary output target scale overscan crop dpi mode dynamic aa method "
        "historyPct historySamples cut jitter fov blur blurMax blurShow blurQuality dofShow "
        "dofQuality focus iris evBias hdr hdrTarget format gamut").split()


def records(text, name, frames, index="f"):
    out = {}
    for body in re.findall(r"\b"+name+r" ([^\r\n]+)",text):
        item = dict(token.split("=",1) for token in body.split() if "=" in token)
        f = int(item[index])
        if f not in frames:
            continue
        if f in out:
            raise ValueError(f"ambiguous {name} at {f}")
        out[f] = item
    if len(out)!=len(frames):
        raise ValueError(f"incomplete {name}")
    return out


def load(text, frames, trial):
    if re.findall(r"RAD_STOP pending=(\d+)",text)!=["0"]:
        raise ValueError("need one closed review without pending reads")
    canopy = re.findall(r"WILDWOOD_CANOPY parents=(\d+) snapshot=([a-f0-9]+)",text)
    if len(canopy)!=1:
        raise ValueError("need one unambiguous canopy")
    host = records(text,"MOTION_HOST",frames)
    cloth = records(text,"MOTION_CLOTH",frames)
    requests = records(text,"MOTION_REQUEST",frames,"frame")
    views,points,gpu,buffers,drops = Motion.parse(text.splitlines())
    selected = {f:(k,d) for (f,k),d in views.items() if f in frames}
    count = sum(f in frames for f,k in views)
    if drops or len(selected)!=len(frames) or count!=len(frames) or len({k for k,d in selected.values()})!=1:
        raise ValueError("require a single stable view and no review drops")
    setup, exposure, gust = {},{},{}
    for f,(key,v) in selected.items():
        h,c,b = host[f],cloth[f],buffers.get(f)
        if (not b or not key or h["view"]!="0" or h["first"]!="0" or v["cut"]!="0" or
                not Motion.configuration(v,b)["equal_pixels"]):
            raise ValueError(f"non-continuous or scaled main view at {f}")
        setup[f] = (tuple(h[k] for k in HOST),tuple(v[k] for k in VIEW),
                    tuple(c[k] for k in ("wx","wy","wet","pack","reset")),
                    b["format"],b["size"],requests[f]["dt"])
        exposure[f] = Motion.numbers(v["exposure"],1)[0]
        gust[f] = Motion.numbers(c["gust"],1)[0]
        if exposure[f]<=0 or not 0<=gust[f]<=1:
            raise ValueError("invalid exposure or gust")
    grouped = {tag:{} for tag in TAGS}
    for row in Motion.observations(views,points,gpu):
        f,tag = row["f"], row["tag"]
        if f not in frames or not tag.startswith("Hem"):
            continue
        name,identity = tag.rsplit("_",1)
        point = points[f,row["key"],tag]
        if (name not in TAGS or identity!=cloth[f]["id"] or int(point["vertex"])!=TAGS[name]
                or f in grouped[name]):
            raise ValueError(f"unexpected cape identity at {f}")
        evidence = row.get("submission")
        if trial and (not evidence or not evidence["requested"]):
            raise ValueError("missing cape trial UV evidence")
        if not trial and evidence and (evidence["requested"] or evidence["bound"]):
            raise ValueError("trial in control")
        grouped[name][f] = row
    if not all(grouped.values()):
        raise ValueError("missing hem track")
    if not trial and re.search(r"(?i)(?<!\w)-RadianceCapeVelocity\b",text):
        raise ValueError("cape switch in legacy control")
    return dict(canopy=canopy[0],setup=setup,exposure=exposure,gust=gust,groups=grouped)


def group(rows, trial):
    def state(row):
        return row.get("submission",{}).get("state","legacy")
    def allowed(row):
        return state(row)=="matched" if trial else state(row) in ("control","legacy")
    moving = [r for r in rows.values() if r["flex"]>=.5]
    vectors = [r for r in moving if r["status"]=="vector" and allowed(r)]
    def errors(items):
        return dict(n=len(items), full=Motion.quantiles([r["full_error"] for r in items]),
                    rigid=Motion.quantiles([r["rigid_error"] for r in items]),
                    closer_full=sum(r["full_error"]<r["rigid_error"] for r in items))
    return dict(tracked=len(rows),status=Counter(r["status"] for r in rows.values()),
                submission=Counter(state(r) for r in rows.values()),
                moving=Counter(r["status"] for r in moving),usable=errors(vectors),
                by_flex_px={name:errors([r for r in vectors if low<=r["flex"]<high])
                            for name,low,high in (("0.5-2",.5,2),("2-5",2,5),("5-10",5,10),
                                                  ("10+",10,math.inf))})


def compare(a,b):
    if a["canopy"]!=b["canopy"] or a["setup"]!=b["setup"]:
        raise ValueError("different canopy, route, equipment, input or view controls")
    frames = a["setup"]
    du = [abs(a["gust"][f]-b["gust"][f]) for f in frames]
    ev = [abs(math.log2(a["exposure"][f]/b["exposure"][f])) for f in frames]
    tracks = {}
    for name in TAGS:
        x,y = a["groups"][name],b["groups"][name]
        overlap = sorted(x.keys() & y.keys())
        separation = [math.dist(x[f]["xy"],y[f]["xy"]) for f in overlap]
        control,trial = group(x,False),group(y,True)
        common = [k for k,v in control["by_flex_px"].items() if v["n"] and trial["by_flex_px"][k]["n"]]
        tracks[name] = dict(control=control,trial=trial,untracked=[len(frames)-len(x),len(frames)-len(y)],
                            common_bins=common,projected_separation_px=Motion.quantiles(separation))
    return dict(frames=len(frames),gust_changed=sum(d>0 for d in du),gust_delta=Motion.quantiles(du),
                exposure_delta_stops=Motion.quantiles(ev),tracks=tracks)


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("control",type=Path)
    cli.add_argument("trial",type=Path)
    cli.add_argument("--first",type=int,default=958)
    cli.add_argument("--last",type=int,default=1245)
    args = cli.parse_args()
    if not 0<args.first<=args.last:
        cli.error("choose a positive inclusive frame window")
    window = range(args.first,args.last+1)
    controls = load(args.control.read_text(encoding="utf-8-sig",errors="replace"),window,False)
    treatment = load(args.trial.read_text(encoding="utf-8-sig",errors="replace"),window,True)
    print(json.dumps(compare(controls,treatment),indent=2,allow_nan=False))
