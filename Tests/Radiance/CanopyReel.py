"""Verify and play captured Pines frames directly from a closed pair of editor runs."""
import argparse
import json
import math
from pathlib import Path
import re
import struct
import sys

import ForestLight as route
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CanopyDepth as cd


def take(key, model):
    if not re.fullmatch("ForestLight[0-9]+[A-Za-z0-9]+",key):
        raise ValueError(key)
    s=(route.Package.LOG/(key+".log")).read_text(errors="replace")
    if any(x not in s for x in ("LogExit: Exiting", "RAD_STOP pending=0", "-CanopyReel",
                                "-CanopyWind", "WOODLAND_SEATS total=8922 missing=0")) or any(
            x in s for x in ("-ZephyrOff", "Fatal error", ": Error:", "Ensure condition failed")):
        raise ValueError("incomplete clip or inactive weather")
    route.check_crossing(s,"A",False,False,model)
    route.check_upward(s,[1157,1329,1487,1647,1808],False,model)
    traces=re.findall(r'\[ *(\d+)\]LogCore: Display: Tracing Screenshot "ScreenShot(\d+)" taken with size: 1600 x 900',s)
    # The first rehearsal had a one-frame gap before the regular view.
    # Only use its continuous prefix. Never substitute a neighbouring frame.
    n=24 if len(traces)==73 else 23
    if len(traces)!=49+n or any(int(r[1])!=i for i,r in enumerate(traces)):
        raise ValueError("missing frames")
    rows=cd.index(s)
    crystals={}
    for f,row in re.findall(r"RAD_CRYSTAL f=(\d+) (.+)",s):
        crystals.setdefault(int(f),[]).append(cd.fields(row))
    root=route.Package.ROOT/"Tests"/("BookRoute-"+key)/"Saved/Screenshots/WindowsEditor"
    clips=[]
    for start,idx,size in ((1133,1,n),(1204,5+n,24)):
        clip=[]
        for j in range(size):
            f=start+j
            shot=idx+j
            if int(traces[shot][0])!=f%1000:
                raise ValueError(f"screenshot {shot} is not frame {f}")
            image=root/f"ScreenShot{shot:05}.png"
            with image.open("rb") as stream:
                if stream.read(24)!=b"\x89PNG\r\n\x1a\n"+struct.pack(">I4sII",13,b"IHDR",1600,900):
                    raise ValueError(image)
            camera,=crystals[f]
            if not math.isclose(float(camera["dt"]),1/24,abs_tol=1.e-7):
                raise ValueError("clock")
            pitch=cd.numbers(camera["aim"],3)[0]
            if abs(pitch-(88 if idx==1 else 0))>2:
                raise ValueError("bearing")
            view=cd.one(rows,"RAD_VIEW",f)
            if view["cut"]!="0" or any(view[k]!=cd.FRAME for k in ("primary","output")) or view["secondary"]!="1600,900":
                raise ValueError("projection")
            projection=tuple(view[k] for k in ("jitter","fov","scale","aa","method","blur"))
            cloth=cd.one(rows,"MOTION_CLOTH",f)
            wind=cd.crown_clock(cd.one(rows,"RAD_CROWN_CLOCK",f),camera,cloth)
            clip.append((image.as_uri(),camera,projection,wind,cloth["gust"]))
        clips.append(clip)
    walk=clips[1]
    travel=math.dist(*(cd.numbers(walk[j][1]["eye"],3) for j in (0,-1)))
    if travel<200:
        raise ValueError("no continuous walk")
    return clips


def pair(stock,trial):
    output=[]
    for a,b in zip(stock,trial,strict=True):
        gust=0
        for left,right in zip(a,b,strict=True):
            if left[1:4]!=right[1:4]:
                raise ValueError(f"unmatched camera, wind or projection at {left[1]['sim']}")
            gust+=left[4]!=right[4]
        output.append(dict(left=[r[0] for r in a],right=[r[0] for r in b],gust=gust))
    return output


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("original")
    p.add_argument("palmate")
    p.add_argument("output",type=Path)
    args=p.parse_args()
    clips=pair(take(args.original,0),take(args.palmate,4))
    template=Path(__file__).with_suffix(".html").read_text(encoding="utf8")
    with args.output.open("x",encoding="utf8") as out:
        out.write(template.replace("/*CLIPS*/",json.dumps(clips)))
    print([(len(c["left"]),c["gust"]) for c in clips])
