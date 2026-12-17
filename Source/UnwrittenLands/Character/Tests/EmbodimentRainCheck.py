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
EVENT = re.compile(r"\[\s*(\d+)\]Log\w+: (?:Display: )?EMBODY_(TUNIC|RAIN|SEAM) (.*)$")


def read(text):
    commands = re.findall(r"LogInit: Command Line: (.+)", text)
    flags = {"-benchmark", "-fps=24", "-unattended", "-IslandOutfit", "-FaceControls",
             "-CheckExplorerSeams", "-CheckExplorerMantle"}
    require(len(commands)==1 and "EmbodimentRain.py" in commands[0] and
            flags <= set(commands[0].split()), "Need the instrumented regular island route")
    require("Log file closed" in text and text.count("EMBODY_FILM PASS regular frames=312 ")==1 and
            not re.search(r": Error:|LogMaterial: Warning:|EMBODY_\w+ (?:FAIL|DEFER)|GENESIS_REVIEW YIELD",text),
            "Incomplete or interrupted route, material warning or error")
    rows, poses = {}, []
    fit = pending = None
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
            require(pending is None and data.startswith(f"i={i} ") and i<312 and fit and
                    (frame-fit[0])%1000<=1, f"Missing, out-of-order or stale pose {i}")
            pose = {}
            for k,value in re.findall(r"(\w+)=(\S+)", data):
                row = tuple(map(float,value.split(",")))
                require(all(map(math.isfinite,row)), f"Invalid {k} on pose {i}")
                pose[k] = row
            require(all(len(pose.get(k,()))==3 for k in ("top","nape","hem","wet")) and
                    len(pose.get("speed",()))==1, f"Missing motion data on pose {i}")
            poses.append(pose)
            if i in SCHEDULE:
                pending = frame,i,fit
        else:
            row = survey(data)
            i = row["shot"]
            require(pending and pending[:2]==(frame,i) and pending[2][1]==row["lod"] and
                    i not in rows and abs(row["speed"]-poses[i]["speed"][0])<.025,
                    f"Unexpected survey or different pose at {i}")
            row["source"] = pending[2][2]
            rows[i] = row
            pending = None
    require(len(poses)==312 and list(rows)==SCHEDULE and pending is None, "Incomplete pose or seam evidence")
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
    require(not any(r["pairs"] for r in rows.values()),"Sampled cloak intersections")
    require(excursion("top")>.005 and excursion("nape")>.005,"Stationary hair during tailwind")
    print(f"EMBODY_RAINCHECK PASS {len(rows)} poses with zero crossing pairs")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    try:
        check(parser.parse_args().log.read_text(encoding="utf-8-sig"))
    except (OSError,ValueError) as exc:
        parser.error(str(exc))
