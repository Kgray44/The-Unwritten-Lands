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


def dark_sides(img):
    # Backlit chestnut hair on the inspection arc before the camera
    # moves around. Skip the top, where the crown tapers quickly.
    r,g,b = img[153:175,450:585].transpose(2,0,1)
    select = (r<70)&(g<55)&(b<51)&(r>=g-2)
    band = np.lib.stride_tricks.sliding_window_view(select,6,axis=1).sum(axis=2)>=5
    left = np.argmax(band,axis=1)
    right = 134-np.argmax(band[:,::-1],axis=1)
    require(band.any(axis=1).all() and left.min()>8 and right.max()<126 and
            np.median(right-left)>45 and np.median(right-left)<78,"Lost hair outline")
    return np.median(left)+450,np.median(right)+450


def side_report(sides):
    # Keep side motion and changing width separate. The latter cancels
    # horizontal movement of the head. All units here are screen pixels.
    left,right = np.array(sides).T
    width = right-left
    print("Ear-level left, right relative to shoulder, width p05-p95 px",
          np.ptp(np.percentile([left,right,width],[5,95],axis=1),axis=0))
    print("Width max jump px/frame",np.abs(np.diff(width)).max())
    for name,signal in (("left",left),("right",right),("width",width)):
        # Use a common short moving average to separate finer motion
        # from the much slower turn of the character.
        fast = signal[6:-6]-np.convolve(signal,np.ones(13)/13.,mode="valid")
        print(name,"RMS relative to 13-frame average %.3f px"%np.sqrt(np.mean(fast**2)))


def inspect(file):
    raw = file.read_text(encoding="utf-8-sig")
    rows,poses = read(raw)
    require(len(rows)==312 and not any(v["pairs"] or v.get("shoes",1) for v in rows.values()),
            "Expected complete garment and boot audit")
    shots = re.findall(r'Tracing Screenshot "ScreenShot(\d+)" taken with size: 1014 x 550',raw)
    require(len(shots)==312 and all(int(k)==int(shots[0])+i for i,k in enumerate(shots)),"Incomplete film")
    motion,sides = [],[]
    for k in shots[168:225]:
        with Image.open(Path("Saved/Screenshots/WindowsEditor")/("ScreenShot"+k+".png")) as picture:
            require(picture.size==(1014,550),"Unexpected render resolution")
            img = np.asarray(picture,dtype=np.int16)[:,:,:3]
        shoulder = outline(img,205,212)
        motion.append(outline(img,420,461)-shoulder)
        left,right = dark_sides(img)
        sides.append([left-shoulder,right-shoulder])
    span = np.ptp(np.percentile(motion,[5,95]))
    jump = np.abs(np.diff(motion)).max()
    print(file.stem,"left edge travel p05-p95 %.2f px, peak change %.2f px/frame"%(span,jump))
    side_report(sides)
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
