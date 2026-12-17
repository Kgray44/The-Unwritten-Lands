"""Measure motion in the matched 1014x550 rear gust shot. Requires NumPy and Pillow.

The centre of the hem leaves the picture. Measure the left outline
relative to the shoulder above the braid. Report screen motion and,
if recorded, the separate solver-space movement of the actual corners.
"""
import argparse
from pathlib import Path
import re

import numpy as np
from PIL import Image

from EmbodimentRainCheck import read, require


def outline(img,top,bottom):
    r,g,b = img[top:bottom,270:530].transpose(2,0,1)
    wool = (g-r>=10)&(b-r>=10)&(b+6>=g)&(r<100)&(b<152)
    # Reject isolated needles and rain. Require a continuous patch of
    # juniper wool in at least ten of twelve adjacent pixels.
    mask = np.lib.stride_tricks.sliding_window_view(wool,12,axis=1).sum(axis=2)>=10
    x = mask.argmax(axis=1)
    require(mask.any(axis=1).all() and np.ptp(x)<35 and x.min()>0,"Inspect shifted or occluded outline")
    return np.median(x)+270


def inspect(file):
    raw = file.read_text(encoding="utf-8-sig")
    rows,poses = read(raw)
    require(len(rows)==312 and not any(v["pairs"] or v.get("shoes",1) for v in rows.values()),
            "Expected complete garment and boot audit")
    shots = re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: 1014 x 550',raw)
    require(len(shots)==312 and all(int(k)==int(shots[0])+i for i,k in enumerate(shots)),"Incomplete film")
    motion = []
    for k in shots[168:225]:
        with Image.open(Path("Saved/Screenshots/WindowsEditor")/("ScreenShot"+k+".png")) as picture:
            require(picture.size==(1014,550),"Unexpected render resolution")
            img = np.asarray(picture,dtype=np.int16)[:,:,:3]
        motion.append(outline(img,420,461)-outline(img,205,212))
    span = np.ptp(np.percentile(motion,[5,95]))
    jump = np.abs(np.diff(motion)).max()
    print(file.stem,"left edge travel p05-p95 %.2f px, peak change %.2f px/frame"%(span,jump))
    corners = re.findall(r"EMBODY_EDGE i=(\d+) samples=([-\d.,]+)",raw)
    if corners:
        require([int(i) for i,s in corners]==list(range(312)),"Incomplete edge survey")
        values = np.array([list(map(float,s.split(","))) for i,s in corners])
        require(values.shape==(312,4) and np.isfinite(values).all(),"Invalid edge samples")
        print("Tailwind corner travel and bend range, cm on left then right",np.ptp(values[168:225],axis=0))
    return np.array([[*p["wet"],p["air"][0],p["speed"][0]] for p in poses])


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original",type=Path)
    parser.add_argument("trial",type=Path,nargs="?")
    args = parser.parse_args()
    before = inspect(args.original)
    if args.trial:
        after = inspect(args.trial)
        require(np.allclose(before,after,atol=[.001,.001,.001,.01,.02],rtol=0.),
                "Air, moisture or speed mismatch")
        print("EMBODY_EDGE PASS matched route")
