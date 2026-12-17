"""Compare matched Windward profile runs. Requires NumPy.

Measure a change of curvature relative to the cloth's own chords.
A rotating rigid board should have zero change by this measure.
"""
import argparse
from pathlib import Path
import re

import numpy as np

from EmbodimentRainCheck import read, require


def bend(p):
    # For each consecutive group of five samples, take the distance
    # from its middle sample to the line between its two ends.
    u = p[:,:,4:]-p[:,:,:-4]
    v = p[:,:,2:-2]-p[:,:,:-4]
    length = np.linalg.norm(u,axis=3)
    require(np.min(length)>.01,"Collapsed strip")
    return np.linalg.norm(np.cross(u,v),axis=3)/length


def load(file,*,candidate=False):
    raw = file.read_text(encoding="utf-8-sig")
    rows,poses = read(raw)
    if candidate:
        # read() accepts older controls without the tilted separation
        # probe, but a candidate needs all frames and an actual upturn.
        layers = re.findall(r"EMBODY_LAYER i=(\d+) clearance=([-\d.]+) rising=(\d+)",raw)
        require(len(layers)==312 and any(int(n)>0 for _,_,n in layers),
                "Need the full layer survey including a rising fold")
    require("-capeprofile" in raw.lower() and "-checkexplorersheet" in raw.lower(),"Expected the full profile route")
    require(len(rows)==312 and not any(v["pairs"] or v.get("shoes",1) for v in rows.values()),"Garment contact")
    samples = re.findall(r"\[\s*(\d+)\]LogPython: EMBODY_FALL i=(\d+) strips=([-\d.,]+)",raw)
    require(len(samples)==312 and all(int(i)==j and int(tick)==rows[j]["tick"]
            for j,(tick,i,_) in enumerate(samples)),"Missing or stale strips")
    p = np.array([list(map(float,s.split(","))) for tick,i,s in samples])
    require(p.shape==(312,165) and np.isfinite(p).all(),"Invalid drape sample")
    route = np.array([[*v["wet"],*v["air"],*v["speed"],*v["rise"]] for v in poses])
    return p.reshape(312,5,11,3),route


def describe(p):
    release = np.abs(np.diff(p[230:298,(0,4),-1,0],n=2,axis=0))
    print("Peak release second differences, left/right cm per frame squared",
          release.max(axis=0).round(3),"at frames",231+release.argmax(axis=0))
    changes = []
    for name,lo,hi in (("run",24,54),("jump",54,88),("turn",130,168),
                       ("tailwind",168,225),("release",245,312)):
        section = p[lo:hi]
        motion = np.ptp(np.percentile(bend(section),[5,95],axis=0),axis=0)
        mean = motion.mean(axis=0)
        interior = motion[1:4,2:6].mean()
        hem = np.ptp(section[:,:,-1,0],axis=0)
        print(name,"interior %.3f cm"%interior,"all bands",mean.round(2),"hem depth travel",hem.round(2))
        changes.append(interior)
    return np.array(changes)


def compare(old,new):
    require(old.resolve()!=new.resolve(),"Separate captures required")
    a,route = load(old)
    b,other = load(new,candidate=True)
    require(np.allclose(route,other,atol=[.001,.001,.001,.01,.02,.02],rtol=0.),"Different exposure or movement")
    require(np.max(np.abs(a[:,:,0]-b[:,:,0]))<.03,"Shoulder seam moved")
    print(old.stem)
    baseline = describe(a)
    print(new.stem)
    trial = describe(b)
    print("Interior changes cm",np.round(trial-baseline,3))
    print("EMBODY_CAPE PASS matched route and shoulder seam")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original",type=Path)
    parser.add_argument("trial",type=Path)
    args = parser.parse_args()
    compare(args.original,args.trial)
