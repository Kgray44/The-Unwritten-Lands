"""Compare actual 1280x720 Drumlins BookRoute visits without launching UE.

Usage: TrailWalk.py <evidence-and-tests-root> <run> [<run> ...]
Checks terrain, first-person switch, stand IDs and logged player position.
Inspect plant and shadow changes, FOV, weather and exposure separately.
No resampling or colour adjustment. Display Y and R-G use 8-bit values.
"""
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image
from SodScale import CROPS


def require_one(pattern,data):
    matches = re.findall(pattern,data)
    if len(matches)!=1:
        raise ValueError(f"{pattern} has {len(matches)} matches")
    return matches[0]


def study(root,run):
    log = (root/"Evidence"/(run+".log")).read_text(encoding="utf-8",errors="replace")
    folder = root/"Tests"/("BookRoute-"+run)/"Saved/Screenshots/WindowsEditor"
    ready = "VALLEY_READY recipe=8 available=1 producer=54530107 digest=845b1ddb"
    if log.count(ready)!=2:
        raise ValueError("Expected both Drumlins 845b1ddb visits")
    before,first,second = log.split(ready)
    inputs = [before,first]
    observations = [first,second]
    keys = []
    for enter in inputs:
        terrain = require_one(r"VALLEY_MESH points=(\d+) faces=(\d+) fields=1 sampled=(\d+) stream=(\d+) rate=([\d.]+)",enter)
        if terrain[0]!=terrain[2]:
            raise ValueError("Incomplete site data")
        stand = require_one(r"WILDWOOD_FOREST digest=845b1ddb trees=(\d+) bodies=(\d+) outside=(\d+) groups=(\d+) ids=(\w+)",enter)
        surface = require_one(r"VERDANT_SURFACES rock=MI_Gneiss soil=MI_(Fracture|Catchment|Litter|Sod)\b",enter)
        keys.append((terrain,stand,surface))
    if keys[0]!=keys[1]:
        raise ValueError("Terrain, stand, or material changed between visits")
    terrain,stand,surface = keys[0]
    poses,rows = [],[]
    for shot in [*CROPS,18]:
        data = observations[int(shot==18)]
        marker = r'\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "ScreenShot'+f'{shot:05d}'+r'" taken with size: 1280 x 720'
        frame = require_one(marker,data)
        prior = data[:re.search(marker,data).start()]
        if shot!=18 and "GENESIS_VIEW first=1" not in prior:
            raise ValueError("Missing first-person switch")
        if surface in ("Litter","Sod") and ("WILDWOOD_LITTER bound=1" not in prior or
                                          "WILDWOOD_LITTER bound=0" in prior):
            raise ValueError(f"Unconfirmed canopy binding before frame {shot}")
        pos = require_one(r"\[\s*"+frame+r"\]LogCharacterMovement: [^\n]+ FindFloor: [^\n]+"
                          r" at location X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)",data)
        poses.append(pos)
        with Image.open(folder/f"ScreenShot{shot:05d}.png") as image:
            if image.size!=(1280,720):
                raise ValueError("Unexpected image dimensions")
            pixels = np.asarray(image)[:,:,:3].astype(float)
        for rect in CROPS.get(shot,((558,641,174,70),)):
            x,y,w,h = rect
            rgb = pixels[y:y+h,x:x+w]
            luma = rgb@[.2126,.7152,.0722]
            signal = rgb[:,:,0]-rgb[:,:,1]
            rms = [np.sqrt(np.mean(np.diff(luma,2,d)**2)) for d in (1,0)]
            rows.append((shot,rect,np.round([luma.mean(),signal.std(),*rms],2)))
    return (terrain,stand,poses),surface,rows


def compare(root,runs):
    baseline = None
    for run in runs:
        inputs,surface,rows = study(root,run)
        if baseline is not None and inputs!=baseline:
            raise ValueError("Terrain, trees or actor positions differ")
        baseline = inputs
        print(run,surface,"Y mean, R-G std, 2nd-difference RMS horizontal/vertical")
        for row in rows:
            print(*row)
    print("matched inputs",baseline)


if __name__=="__main__":
    compare(Path(sys.argv[1]),sys.argv[2:])
