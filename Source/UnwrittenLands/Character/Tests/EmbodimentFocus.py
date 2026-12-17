"""Compare the same close-up in two complete, unedited PIE screenshot sets.

Run at the repository root. Requires Pillow and numpy. This measures an
image-space effect, not the physical iris size or the angle of either eye.
"""
import argparse
from pathlib import Path
import re

import numpy as np
from PIL import Image

from EmbodimentIris import check, sample


def dark_span(rgb, x, y):
    # Five rows through the pupil. Estimate a local midpoint between the
    # darkest part of the pupil and the iris, avoiding the outer limbal ring.
    i,j = round(y),round(x)
    strip = np.median(rgb[i-2:i+3,j-12:j+13,:3].mean(axis=2),axis=0)
    reference = np.median(np.r_[strip[2:6],strip[-6:-2]])
    threshold = (reference+np.min(strip[9:16]))*.5
    return int(np.count_nonzero(strip[5:20]<threshold))


def frames(log, adaptive):
    text = log.read_text(encoding="utf-8-sig",errors="replace")
    line, = re.findall(r"LogInit: Command Line: (.+)",text)
    args = set(line.split())
    required = {"-ExplorerBriar","-ExplorerLinden","-ExplorerRowan","-ExplorerRidge",
                "-ExplorerShots","-ExplorerDetail","-PortraitStudy","-FittingMirror"}
    if not required<=args or ("-ExplorerIris" in args)!=adaptive:
        raise ValueError("Expected Rowan and Ridge in both recordings, adaptive eyes only in the second")
    if "EMBODY_CUT_MESH PASS active=SM_RowanFace" not in text or "EMBODY_DETAIL_VIEW PASS" not in text:
        raise ValueError("Unexpected head or camera")
    lens = re.findall(r"EMBODY_LENS frame=(\d) horizontal_cm=([\d.]+) height_cm=([\d.]+)",text)
    edits = re.findall(r"EMBODY_DETAIL frame=(\d) fov=([\d.]+).*? action=(.*)",text)
    if len(lens)!=7 or len(edits)!=7 or any(f!="45.00" for _,f,_ in edits):
        raise ValueError("Incomplete lens or appearance edits")
    readings = re.findall(r"EMBODY_FOCUS frame=(\d) radius=([\d.]+) turn=([\d.]+)",text)
    if adaptive:
        if ("EMBODY_PUPILS PASS" not in text or len(readings)!=7 or
                any(float(r)>=.3175 or abs(float(a)-2.528)>.05 for _,r,a in readings)):
            raise ValueError("Missing pupil contraction or expected lens focus")
    elif readings:
        raise ValueError("Unexpected eye control on reference")
    check(log)
    return re.findall(r'Tracing Screenshot "(ScreenShot\d+)"',text)[-7:],lens,edits


def measure(shots):
    result = []
    for name in shots:
        with Image.open(Path("Saved/Screenshots/WindowsEditor")/(name+".png")) as image:
            rgb = np.asarray(image)
            eyes = [sample(rgb,x) for x in (391,529)]
            spans = [dark_span(rgb,x,y) for x,y,*_ in eyes]
        result.append([eyes[1][0]-eyes[0][0],*spans])
    return np.array(result)


def compare(before,after):
    old,lens,edits = frames(before,False)
    new,other,looks = frames(after,True)
    if set(old)&set(new) or lens!=other or edits!=looks:
        raise ValueError("Record distinct takes with matching arm lengths, heights, colors and camera")
    a,b = measure(old),measure(new)
    print("Before and after, pixels. Median center spacing and dark spans",
          np.median(a,axis=0),np.median(b,axis=0))
    print("Paired median change",np.median(b-a,axis=0))
    if np.median((b-a)[:,0])>=0 or np.median((b-a)[:,1:])>=0:
        raise ValueError("Inward shift or contraction not resolved in displayed pixels")
    print("PASS both effects visible across the seven paired frames")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixed",type=Path)
    parser.add_argument("adaptive",type=Path)
    args = parser.parse_args()
    compare(args.fixed,args.adaptive)
