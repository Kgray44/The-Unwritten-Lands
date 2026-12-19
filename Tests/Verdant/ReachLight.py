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


def band_energy(luma):
    # Compare the same riffle highlight in the two recorded frames. Sum row
    # power after detrending. A single horizontal period dominates River C.
    region=luma[267:341,525:699]
    n=region.shape[1]
    x=np.linspace(-1.,1.,n)
    high=region-region.mean(axis=1,keepdims=True)-np.outer(region@x/(x@x),x)
    spectrum=np.sum(abs(np.fft.rfft(high*np.hanning(n)))**2,axis=0)
    band=np.arange(6,38)
    k=band[np.argmax(spectrum[band])]
    return n/k,100*spectrum[k]/max(1.e-9,spectrum[band].sum()),np.std(high)


def highlight(pair, site):
    """Fixed Corrie screen areas chosen on Shoals before the Brook draw.

    Test whether a broad highlight persists on the *same* pixels. The two
    samples are 14 steps apart. The shadow edge also crosses bed pebbles.
    """
    if site=="Stillwater":
        # Between the rock silhouette and the bottom visible at right.
        glare=np.stack([v[126:386,690:812] for v in pair])
        # Slanted light / shade boundary above the submerged stones.
        # Locate the strongest 6 px step on each of 66 scanlines.
        shade=np.stack([v[30:96,757:874] for v in pair])
        jump=np.abs(shade[:,:,6:]-shade[:,:,:-6])
        print("Pool edge median row maximum, six pixels",*(round(float(n),2)
              for n in np.median(jump.max(axis=2),axis=1)))
    elif site=="Riffle":
        glare=np.stack([v[230:430,584:804] for v in pair])
    else:
        return
    hot=glare>245.
    print(site,"glare mean %, persistent %, changed %, median absolute Y step",
          *(round(float(n),3) for n in (100*hot.mean(),100*(hot[0]&hot[1]).mean(),
            100*(hot[0]!=hot[1]).mean(),np.median(abs(glare[0]-glare[1])))))


def measure(log):
    text=log.read_text(errors="replace")
    assert "-WildwoodReachReview" in text
    corrie = "-WildwoodCorries" in text
    assert corrie == ("-WildwoodStudy" in text)
    eyes=audit(log)
    water=re.findall(r"REGION_WATER [^\r\n]+", text)
    assert len(eyes)==8 and len(water)==3
    # Direct Corrie starts in the valley and omits three picker captures.
    shots = [int(x) for x in re.findall(r'CsvExecCommand : Shot" \[Frame (\d+)\]',text)]
    before = text[:text.index('CsvExecCommand : Shot" [Frame 1359]')]
    first = shots.index(1359) + before.count('CsvExecCommand : Genesis.BookRoute Frame"')
    assert first == (16 if corrie else 19)
    assert shots[16:22]==[
        1359,1373,1447,1461,1535,1549]
    folder=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved/Screenshots/WindowsEditor"
    print(log.stem, "site / area / median Y / % Y>245 / mean horizontal step / change over 14 frames")
    # The 204 gravel and glare boxes do not register on 232. Use the same
    # central square about the measured channel target at all three sites.
    areas_by_site = {k: ((544,264,736,456),) for k in PATCHES} if corrie else PATCHES
    for name,areas in areas_by_site.items():
        idx=first+2*REACH.index(name)
        pair=[frame(folder,i) for i in (idx,idx+1)]
        if corrie:
            highlight(pair,name)
        if name=="Riffle" and not corrie:
            for i,v in enumerate(pair):
                print("Highlight period px / share % / RMS",idx+i,*(round(float(t),3) for t in band_energy(v)))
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
