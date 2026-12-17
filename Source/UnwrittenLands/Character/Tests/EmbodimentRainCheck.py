"""Validate actual cloth triangles and motion on the regular Windward film.

Run with the completed EmbodimentRain.py log. The PIE PASS marker covers
only the capture. A missed survey, stale pose or intersection fails here.
"""
import argparse
import math
from pathlib import Path
import re

from EmbodimentMantle import require
from EmbodimentSeams import ZONES, survey


SCHEDULE = [i for i in range(312) if i%6==0 or 50<=i<=80 or 154<=i<=224]
EVENT = re.compile(r"\[\s*(\d+)\]Log\w+: (?:Display: )?EMBODY_(TUNIC|RAIN|SEAM|SHOE) (.*)$")


def read(text):
    commands = re.findall(r"LogInit: Command Line: (.+)", text)
    flags = {"-benchmark", "-fps=24", "-unattended", "-IslandOutfit", "-FaceControls",
             "-CheckExplorerSeams", "-CheckExplorerMantle"}
    switches = set(commands[0].lower().split()) if len(commands)==1 else set()
    command = commands[0] if len(commands)==1 else ""
    # Core dispatches the same script via runpy to support checkout names
    # containing spaces. Require the actual regular outfit on that route.
    combined = ('-ExecCmds="py DiscoveryRoute.py"' in command and "-islandoutfit" in switches and
                "-waymarktest" in switches and "-fieldcamera" not in switches and
                text.count("EMBODY_FOLLOW Wren Ridge Welt normal_cm=")==1)
    require({flag.lower() for flag in flags}<=switches and
            ("EmbodimentRain.py" in command or combined), "Need the instrumented regular island route")
    require("Log file closed" in text and text.count("EMBODY_FILM PASS regular frames=312 ")==1 and
            not re.search(r": Error:|LogMaterial: Warning:|EMBODY_\w+ (?:FAIL|DEFER)|GENESIS_REVIEW YIELD",text),
            "Incomplete or interrupted route, material warning or error")
    boots = "-checkexplorerboots" in switches
    self_test = "-checkexplorersheet" in switches
    dye_test = "-checkexplorerdye" in switches
    require(not self_test or boots,"Self-check requires every pose and boot survey")
    scheduled = list(range(312)) if boots else SCHEDULE
    rows, poses = {}, []
    fit = pending = shoe = None
    for line in text.splitlines():
        event = EVENT.search(line)
        if not event:
            continue
        raw,kind,data = event.groups()
        frame = int(raw)
        if kind=="TUNIC":
            match = re.fullmatch(r"samples=([1-9]\d*) live=1 lod=(\d+) source=(mesh|pattern)",data)
            require(match, f"Lost contact surface at {frame}")
            fit = frame,int(match[2]),match[3]
        elif kind=="RAIN":
            i = len(poses)
            require(shoe is None and pending is None and data.startswith(f"i={i} ") and i<312 and fit and
                    (frame-fit[0])%1000<=1, f"Missing, out-of-order or stale pose {i}")
            pose = {}
            for k,value in re.findall(r"(\w+)=(\S+)", data):
                row = tuple(map(float,value.split(",")))
                require(all(map(math.isfinite,row)), f"Invalid {k} on pose {i}")
                pose[k] = row
            require(all(len(pose.get(k,()))==3 for k in ("top","nape","hem","wet")) and
                    len(pose.get("speed",()))==1, f"Missing motion data on pose {i}")
            poses.append(pose)
            if i in scheduled:
                pending = frame,i,fit
        elif kind=="SHOE":
            match = re.fullmatch(r"shot=(\d+) lod=(\d+) boots=([1-9]\d*) pairs=(\d+)",data)
            require(match and shoe==(frame,int(match[1])),f"Missing or stale boot sample at {frame}")
            rows[int(match[1])]["shoes"] = int(match[4])
            shoe = None
        else:
            row = survey(data)
            i = row["shot"]
            require(pending and pending[:2]==(frame,i) and pending[2][1]==row["lod"] and
                    i not in rows and abs(row["speed"]-poses[i]["speed"][0])<.025,
                    f"Unexpected survey or different pose at {i}")
            row["source"] = pending[2][2]
            row["tick"] = frame
            rows[i] = row
            pending = None
            if boots:
                shoe = frame,i
    require(len(poses)==312 and list(rows)==scheduled and pending is None and shoe is None, "Incomplete pose or seam evidence")
    if dye_test:
        dye = re.findall(r"\[\s*(\d+)\]LogTemp: Display: EMBODY_WOOL_DYE shot=(\d+) red=(\d+) green=(\d+) max_error=([\d.]+)",text)
        require(boots and len(dye)==312,"Incomplete submitted colour survey")
        for i,(frame,k,red,green,error) in enumerate(dye):
            require(int(k)==i and int(frame)==rows[i]["tick"],f"Stale wool sample at {i}")
            require(abs(poses[i]["wet"][2]*255-int(red))<=1.1,f"Stale hem moisture at {i}")
            # Each channel has one byte of quantisation. The green response
            # changes by up to 3.07 bytes for a one-byte change in moisture.
            require(float(error)<4.1,f"Unexpected vertex tint at {i}")
        dry,wet = (f(dye,key=lambda s:int(s[2])) for f in (min,max))
        require(int(wet[3])<.80*int(dry[3]),"Weak wet response at the submitted hem")
        print("Centre hem green bytes, driest and wettest",dry[3],wet[3],"max sheet error",
              max(float(row[4]) for row in dye))
    if self_test:
        folds = re.findall(r"\[\s*(\d+)\]LogPython: EMBODY_FOLD i=(\d+) pairs=(\d+) area=([\d.]+) first=(\S+)",text)
        require(len(folds)==312,"Incomplete self-check")
        for i,(frame,k,count,area,first) in enumerate(folds):
            require(int(k)==i and int(frame)==rows[i]["tick"],f"Stale sheet at {i}")
            require(int(count)==0 and first=="-",f"Self-intersection at {i}, first faces {first}")
            require(math.isfinite(float(area)) and float(area)>.001,f"Collapsed face at {i}")
        print("Free sheet, 800 triangles per sample, minimum triangle area",
              min(float(row[3]) for row in folds),"square cm")
    layers = re.findall(r"EMBODY_LAYER i=(\d+) clearance=([-\d.]+) rising=(\d+)",text)
    if layers:
        require(self_test and [int(i) for i,*_ in layers]==list(range(312)),"Incomplete fold clearance records")
        clearance = min(float(gap) for _,gap,_ in layers)
        print("Inclined clearance cm",clearance,"poses with upward folds",sum(int(n)>0 for _,gap,n in layers))
        require(clearance>.55,"Collapsed layers")
    return rows,poses


def check(text):
    rows,poses = read(text)
    print("Screenshots can render one frame later than a survey. Sources",sorted({r["source"] for r in rows.values()}))
    for title,start,end in (("All",0,312),("Sprint and jump",50,81),("Tailwind",154,225)):
        section = [i for i in rows if start<=i<end]
        hits = [i for i in section if rows[i]["pairs"]]
        print(title, f"{len(hits)}/{len(section)} with crossings",
              *(f"{k}={sum(rows[i][k] for i in section)}" for k in ("pairs",*ZONES)))
        for i in sorted(hits,key=lambda n:-rows[n]["pairs"])[:3]:
            print(f"  frame {i}", *(f"{k}={rows[i][k]}" for k in ZONES if rows[i][k]))
        # Report actual pairwise distances, not movement of the camera.
        def excursion(key):
            offsets = [p[key] for p in poses[start:end]]
            return max(math.dist(a,b) for i,a in enumerate(offsets) for b in offsets[i:])
        print("Local excursion cm",*(f"{k}={excursion(k):.3f}" for k in ("hem","top","nape")))
    if "shoes" in rows[0]:
        grid = re.findall(r"EMBODY_DRAPE_SAMPLE i=(\d+) fall=([-\d.]+) span=([-\d.]+) bend=([-\d.]+)",text)
        require([int(i) for i,*_ in grid]==list(range(312)),"Missing sheet data")
        fall = min(float(v[1]) for v in grid)
        width = min(float(v[2]) for v in grid)
        bend = [float(v[3]) for v in grid]
        print(f"Minimum row drop {fall:.4f} cm, column spacing {width:.4f} cm, "
              f"mid-back bend range {max(bend)-min(bend):.4f} cm")
        require(width>0. and (fall>0. or "EMBODY_LAYER i=" in text),"Reversed edge without separation checks")
        caught = [i for i in rows if rows[i]["shoes"]]
        print("Boot crossings",len(caught),"of",len(rows),"frames",caught[:10])
        require(not caught,"Sampled boot intersections")
    require(not any(r["pairs"] for r in rows.values()),"Sampled cloak intersections")
    require(excursion("top")>.005 and excursion("nape")>.005,"Stationary hair during tailwind")
    # The camera follows the wearer. Measure the lateral offset between
    # the local outer nape guide and the moving crown, excluding translation
    # of the entire cut. Report the exact frames to inspect for visibility.
    span = {i:poses[i]["nape"][1]-poses[i]["top"][1] for i in range(168,225)}
    low = min(span,key=span.get)
    high = max(span,key=span.get)
    print(f"Tailwind lateral nape travel relative to top {span[high]-span[low]:.4f} cm, frames {low} and {high}")
    require(span[high]-span[low]>.3,"Insufficient lateral nape motion in tailwind")
    print(f"EMBODY_RAINCHECK PASS {len(rows)} poses with zero crossing pairs")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    try:
        check(parser.parse_args().log.read_text(encoding="utf-8-sig"))
    except (OSError,ValueError) as exc:
        parser.error(str(exc))
