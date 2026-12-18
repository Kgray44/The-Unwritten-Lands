"""Inspect matched 096 overhead bend crops. Counts include sunlit pixels.
Use only contact film pairs from FootSurvey. No timing or FPS inference.
"""
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image
from FoamPixels import images

ROOT=Path(__file__).resolve().parents[1]/"Saved/Screenshots/WindowsEditor"


def shots(text):
    if not all(flag in text for flag in ("-RibbonFilm","-RibbonAudit","GENESIS_CONTACT_SURVEY PASS","LogExit: Exiting")):
        raise ValueError("Incomplete ford film")
    frames=[(pose,name) for event,pose,name in images(text) if event=="bend"]
    if len(frames)!=36 or any(abs(pose["t"]-(17.8+i/30))>.0001 for i,(pose,name) in enumerate(frames)):
        raise ValueError("Need 36 calibrated samples")
    return frames


def crop(name):
    with Image.open(ROOT/(name+".png")) as image:
        if image.size!=(2048,1280):
            raise ValueError("Expected 2048 by 1280")
        return np.array(image.crop((768,437,1280,843)).convert("RGB"))


def compare(a,b,*,bend_only=False):
    old,new=shots(a),shots(b)
    if any(first[0]!=second[0] for first,second in zip(old,new,strict=True)):
        raise ValueError("Changed camera or time")
    for marker in ["GENESIS_FLECK id=", "GENESIS_FOAM_BATCH "] + (
            ["GENESIS_RIBBON t="] if "-StraightFoam" not in a else []):
        def records(text):
            rows=re.findall(re.escape(marker)+r"([^\r\n]+)",text)
            if bend_only:
                # Restrict the claim to the film itself, with a margin on
                # either side. A whole-route check still requires all rows.
                rows=[row for row in rows if 17.<=float(re.search(r"\bt=([0-9.]+)",marker+row)[1])<=19.2]
                if len(rows)<120:
                    raise ValueError("Incomplete bend evidence")
            return rows
        reference=records(a)
        if not reference or reference!=records(b):
            raise ValueError("Changed simulation or budget at "+marker)
    # Freeze these windows on the control before the thin-tail trial.
    for label,x,y,r,d in [("near boot",202,238,398,406),("far boot",94,141,252,284)]:
        def brightness(frames):
            return np.array([np.all(crop(name)[y:d,x:r]>=210,axis=2).sum() for _,name in frames])
        before,after=brightness(old),brightness(new)
        print(label,"bright pixels over 36 frames",before.sum(),"->",after.sum(),
              "median",np.median(before),"->",np.median(after),
              "frames with highlights",np.count_nonzero(before),"->",np.count_nonzero(after))


if __name__=="__main__":
    frames=sys.argv[1:2]==["--bend-only"]
    if frames:
        print("Bend only, 17.0 to 19.2 s. No full-route comparison.")
    compare(*(Path(p).read_text(errors="replace") for p in sys.argv[2 if frames else 1:]),bend_only=frames)
