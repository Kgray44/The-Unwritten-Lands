"""Measure rendered highlights at fixed reach poses. No inferred gameplay velocities."""
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

from Roam import REACH, audit

# Fixed in the RiverB control before the BrokenCurrent comparison.
# Cover the broad reflection and a second patch of submerged gravel.
PATCHES = {
    "Stillwater": ((530,110,780,350),(850,310,1180,560)),
    "Riffle": ((372,228,740,480),(636,365,809,480)),
    "Boil": ((408,180,840,518),(630,340,840,470)),
}


def frame(folder, index):
    with Image.open(folder/f"ScreenShot{index:05d}.png") as shot:
        assert shot.size==(1280,720)
        return np.asarray(shot.convert("RGB"),dtype=np.float32) @ np.array([.2126,.7152,.0722])


def measure(log):
    text=log.read_text(errors="replace")
    assert "-WildwoodReachReview" in text and "-WildwoodStudy" not in text
    eyes=audit(log)
    water=re.findall(r"REGION_WATER [^\r\n]+", text)
    assert len(eyes)==8 and len(water)==3
    assert [int(x) for x in re.findall(r'CsvExecCommand : Shot" \[Frame (\d+)\]',text)][16:22]==[
        1359,1373,1447,1461,1535,1549]
    folder=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved/Screenshots/WindowsEditor"
    print(log.stem, "site / area / median Y / % Y>245 / mean horizontal step / change over 14 frames")
    for name,areas in PATCHES.items():
        idx=19+2*REACH.index(name)
        pair=[frame(folder,i) for i in (idx,idx+1)]
        for area,(x,y,r,b) in zip(("centre","bed"),areas):
            planes=np.stack([v[y:b,x:r] for v in pair])
            print(name,area,*(round(float(a),3) for a in (
                np.median(planes),100*np.mean(planes>245),np.abs(np.diff(planes,axis=2)).mean(),
                np.abs(planes[1]-planes[0]).mean())))
    return eyes,water


if __name__=="__main__":
    reference=measure(Path(sys.argv[1]))
    for other in sys.argv[2:]:
        assert measure(Path(other))==reference, "different sightline or flow"
