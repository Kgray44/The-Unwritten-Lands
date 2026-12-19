"""Matched rendered High Corrie surfaces. Physical heights come from the live contact test."""
from pathlib import Path
import re
import sys

import numpy as np

from ReachLight import frame
from Roam import audit, CORRIES, SPRING


def pair(before, after):
    legs=[]
    higher="-CorrieHeadwall" in after.read_text(errors="replace")
    for path, fine in ((before,False),(after,True)):
        log=path.read_text(errors="replace")
        eyes=audit(path)
        assert "-WildwoodCorries" in log and "-WildwoodStudy" in log
        assert ("-CorrieRelief" in log)==(fine or higher)
        assert ("-CorrieHeadwall" in log)==(higher and fine)
        sites=tuple(re.findall(r"REGION_SITE name=(\w+) digest=",log))
        assert sites in (CORRIES,SPRING)
        directory=path.parents[1]/"Tests"/("BookRoute-"+path.stem)/"Saved/Screenshots/WindowsEditor"
        flow,=re.findall(r"UPLANDS digest=996ef6ce raw=.*? residual=[.\d]+",log)
        print(path.stem,flow)
        legs.append((sites,flow,eyes,directory))
    original,trial=legs
    assert original[:2]==trial[:2]
    # Pixel boxes chosen on the coarse control. The bank includes moving water.
    boxes=(("Headwall","upper",600,204,960,300),("Headwall","apron",480,440,960,536),
           ("Gravel","stream",480,350,944,414)) if trial[0]==CORRIES else (
           ("Fell","peak",400,200,880,520),("Spring","source",480,265,800,455))
    for site,part,x,y,r,b in boxes:
        k=trial[0].index(site)+2
        assert original[2][k]==trial[2][k],site
        i=12+2*k
        a,c=(np.stack([frame(leg[-1],j)[y:b,x:r] for j in (i,i+1)]) for leg in legs)
        assert a.size>0 and a.shape==c.shape
        def delta(u,v):
            return round(float(np.mean(abs(u-v))),3)
        print(site,part,i,"mean absolute Y difference",delta(a,c),
              "14-frame variation",delta(*a),delta(*c),
              "horizontal contrast",delta(a[:,:,1:],a[:,:,:-1]),delta(c[:,:,1:],c[:,:,:-1]))


if __name__=="__main__":
    pair(*map(Path,sys.argv[1:]))
