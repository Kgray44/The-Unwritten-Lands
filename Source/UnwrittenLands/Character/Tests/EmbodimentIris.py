"""Inspect the two open eyes in the fixed 69 cm PIE swatch route.

Only for EmbodimentWardrobe -ExplorerDetail on the 1014 x 550 test viewport.
The small patches measure displayed color, not raw material parameters.
"""
import argparse
import re
from pathlib import Path
import numpy as np
from PIL import Image


def sample(frame, x):
    # The 69 cm fitting allows small changes of pose. Look for the pupil
    # between two lighter iris patches and limit search to the eye region.
    window = frame[170:257,x-66:x+66,:3].astype(float)
    y,xloc = np.mgrid[16:72,28:104]
    def patch(dx,dy):
        return np.mean([window[y+dy+j,xloc+dx+i] for i in (-2,0,2)
                        for j in (-2,0,2)],axis=0)
    center = patch(0,0)
    ring = np.minimum(patch(-9,0),patch(9,0))
    edge = np.minimum(patch(-19,0),patch(19,0))
    darkness = center.mean(axis=2)
    strength = (ring.mean(axis=2)-darkness)*.7+.3*(edge.mean(axis=2)-darkness)
    iy,ix = np.unravel_index(np.argmax(strength-.75*darkness),strength.shape)
    a,b = x+xloc[iy,ix]-66, y[iy,ix]+170
    pixels = np.concatenate((frame[b-4:b+5,a-11:a-6,:3],frame[b-4:b+5,a+6:a+11,:3]),axis=1)
    rgb=np.median(pixels,axis=(0,1))
    return tuple(round(float(k),1) for k in (a,b,darkness[iy,ix],strength[iy,ix],*rgb))


def check(log):
    data = log.read_text(encoding="utf-8-sig",errors="replace")
    if (not re.search(r"EMBODY_OUTFIT PASS .*details=7",data) or "Log file closed" not in data
            or any(x in data for x in (": Error:", "EMBODY_OUTFIT FAIL", "LogMaterial: Warning:"))):
        raise ValueError("Need the complete detail route")
    shots = re.findall(r'Tracing Screenshot "(ScreenShot\d+)"',data)
    edits = re.findall(r"EMBODY_DETAIL frame=(\d) .*? action=(\w+)",data)
    expected = ["reset","eyes","skin","hair","cut","style","reset"]
    if len(shots)!=29 or edits!=[(str(i),verb) for i,verb in enumerate(expected)]:
        raise ValueError("Unexpected camera sequence")
    for verb,name in zip(expected,shots[-7:]):
        with Image.open(Path("Saved/Screenshots/WindowsEditor")/(name+".png")) as image:
            if image.size!=(1014,550):
                raise ValueError("Mismatched viewport")
            frame = np.asarray(image)
            pair = [sample(frame,x) for x in (391,529)]
        if (not 127.<=pair[1][0]-pair[0][0]<=150. or abs(pair[0][1]-pair[1][1])>12.
                or any(dark>40. or contrast<35. for _,_,dark,contrast,*_ in pair)):
            raise ValueError(f"Check for blink or changed framing at {name}, {pair}")
        for *_,r,g,b in pair:
            correct = (g>r+8. and g>b) if verb in ("eyes","style") else (r>g+8. and g>b)
            if not correct:
                raise ValueError(f"Check iris shade for {verb} in {name}, {pair}")
        print(name,verb,"median RGB",[values[-3:] for values in pair])
    print("PASS 14 visible pupils and iris comparisons")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    check(parser.parse_args().log)
