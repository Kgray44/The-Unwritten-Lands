"""Compare two complete, otherwise identical 60 Hz EmbodimentView takes."""
import argparse
from pathlib import Path
import re

import numpy as np


def read(path):
    log = path.read_text(encoding="utf-8-sig",errors="replace")
    if ("EMBODY_VIEW PASS samples=11" not in log or "Log file closed" not in log or
            any(tag in log for tag in (": Error:", "GENESIS_REVIEW YIELD", "EMBODY_VIEW FAIL"))):
        raise ValueError("Need a complete eleven-pose run")
    line, = re.findall(r"LogInit: Command Line: (.+)",log)
    flags = {s for s in line.lower().split() if s.startswith("-") and
             not s.startswith(("-abslog=","-execcmds=","-modelcontextprotocolport="))}
    required = {"-fingerstudy","-benchmark","-fps=60","-explorerstride","-explorerexpression"}
    if not required<=flags:
        raise ValueError("Use FingerStudy on the 60 Hz expression and stride route")
    matches = re.findall(r"EMBODY_FINGERS t=([\d.]+) side=([lr]) x=([-.\d]+) bend=([\d.,]+)",log)
    samples = []
    for side in "lr":
        rows = np.asarray([[float(t),float(x),*map(float,bends.split(","))]
                           for t,hand,x,bends in matches if hand==side])
        if (len(rows)<64 or rows.shape[1]!=6 or not np.isfinite(rows).all() or
                np.min(np.diff(rows[:,0]))<.016 or np.max(rows[:,2:])>180.):
            raise ValueError("Missing, duplicate or invalid finger readings")
        samples.append(rows)
    if len(samples[0])!=len(samples[1]) or not np.array_equal(samples[0][:,0],samples[1][:,0]):
        raise ValueError("Hands are out of phase")
    return flags,np.stack(samples)


def compare(baseline,trial):
    first,prior = baseline
    second,current = trial
    if "-exploreropenhands" in first or second!=first|{"-exploreropenhands"}:
        raise ValueError("Change only ExplorerOpenHands")
    if (prior.shape!=current.shape or not np.allclose(prior[:,:,:2],current[:,:,:2],
                                                      rtol=0.,atol=[.0002,.2])):
        raise ValueError("Unmatched times or wrists")
    for hand,a,b in zip("lr",prior,current):
        for stage,mask in (("walk",a[:,0]<3.4),("sprint",a[:,0]>=3.4)):
            if mask.sum()<30 or np.ptp(a[mask,1])<18.:
                raise ValueError("Need a full swing in each gait")
            release = a[mask,2:]-b[mask,2:]
            x = a[mask,1]
            fore = np.median(release[x>=np.percentile(x,75.)],axis=0)
            back = np.median(release[x<=np.percentile(x,25.)],axis=0)
            print(hand,stage,"bend reduction in degrees, index through pinky",
                  "forward",fore.round(2),"back",back.round(2))
            if (np.min(release)<-.25 or np.min(fore)<.5 or
                    np.mean(fore)<=np.mean(back)+.5 or np.ptp(fore)<1.):
                raise ValueError("Check grip and stagger through the swing")
    print("PASS forward release on both hands in both gaits")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control",type=Path)
    parser.add_argument("trial",type=Path)
    args = parser.parse_args()
    compare(read(args.control),read(args.trial))
