"""Compare two Windward -CapeStride captures in the runner's frame.

A rigid panel behind the wearer sweeps sideways as the shoulders yaw.
Measure the component of that motion synchronous with each reversal.
Report deformation separately so freezing the cape cannot pass.
"""
import argparse
from pathlib import Path
import re

import numpy as np

from EmbodimentCape import bend
from EmbodimentRainCheck import read, require


# After acceleration and before the jump, including the wind change.
RUN = slice(34,117)


def capture(file,*,candidate=False):
    raw = file.read_text(encoding="utf-8-sig")
    rows,poses = read(raw)
    require("-capestride" in raw.lower() and "-checkexplorersheet" in raw.lower(),
            "Need the full sprint capture")
    require(len(rows)==312 and not any(v["pairs"] or v.get("shoes",1) for v in rows.values()),
            "Garment or boot crossing")
    def samples(prefix):
        data = re.findall(r"\[\s*(\d+)\]LogPython: EMBODY_"+prefix,raw)
        require(len(data)==312 and all(int(i)==j and int(tick)==rows[j]["tick"]
                for j,(tick,i,*_) in enumerate(data)),"Missing or stale "+prefix)
        return data
    if candidate:
        stitch = samples(r"STITCH i=(\d+) cm=([-\d.,]+)")
        lengths = np.array([list(map(float,s.split(","))) for _,_,s in stitch])
        require(lengths.shape==(312,21) and np.isfinite(lengths).all() and np.min(lengths)>.01,
                "Missing or collapsed pin-to-first-row segment")
        print("First row length range cm",lengths.min(),lengths.max(),
              "longest at frame and pin",np.unravel_index(lengths.argmax(),lengths.shape))
    swings = samples(r"SWING i=(\d+) yaw=([-\d.]+) origin=([-\d.,]+)")
    strips = samples(r"FALL i=(\d+) strips=([-\d.,]+)")
    base = np.array([[float(a),*map(float,b.split(","))] for _,_,a,b in swings])
    local = np.array([list(map(float,s.split(","))) for _,_,s in strips])
    require(base.shape==(312,4) and local.shape==(312,165) and
            np.isfinite(base).all() and np.isfinite(local).all(),"Invalid cloth or shoulder data")
    route = np.array([[*v["wet"],*v["air"],*v["speed"],*v["rise"]] for v in poses])
    require(np.min(route[RUN,4])>700. and np.max(abs(route[RUN,5]))<1.,"Need sustained ground sprint")
    return local.reshape(312,5,11,3),base,route


def movement(data):
    p,base,_ = data
    p = p[RUN]
    degrees = base[RUN,0]
    angle = np.radians(degrees[:,None,None])
    # Rotate each strip out of the moving cloak component and translate
    # it back to the character origin. Y is positive to the runner's right.
    side = p[...,0]*np.sin(angle)+p[...,1]*np.cos(angle)+base[RUN,2,None,None]
    traces = np.column_stack((side[:,:,5].mean(axis=1),side[:,:,-1].mean(axis=1),
                              side[:,0,-1],side[:,-1,-1]))
    turn = np.diff(degrees)
    turn -= turn.mean()
    require(np.std(turn)>3. and np.ptp(degrees)>25.,"Insufficient shoulder swing")
    # First differences reject constant offsets. A regression with an
    # intercept also rejects steady drift from a constant crosswind.
    step = np.diff(traces,axis=0)
    gain = (turn @ step)/(turn @ turn)
    peak = np.max(np.abs(step),axis=0)
    flex = np.ptp(np.percentile(bend(p),[5,95],axis=0),axis=0)
    interior = flex[1:4,2:6].mean()
    print("Midpoint, hem, left corner, right corner")
    print("Synchronous travel cm/degree",gain.round(3),"peak one-frame cm",peak.round(2))
    print("Lateral range cm",np.ptp(traces,axis=0).round(2),"interior bending cm",round(interior,2))
    return np.abs(gain),peak,interior


def compare(control,trial):
    prior = capture(control)
    current = capture(trial,candidate=True)
    require(np.allclose(prior[2],current[2],atol=[.001,.001,.001,.01,.02,.02],rtol=0.),
            "Different movement or exposure")
    require(np.max(abs(prior[1]-current[1]))<.03 and np.max(abs(prior[0][:,:,0]-current[0][:,:,0]))<.03,
            "Shoulder pose or seam changed")
    print(control.stem)
    before,old_peak,old_bend = movement(prior)
    print(trial.stem)
    after,new_peak,new_bend = movement(current)
    require(np.all(after<.75*before),"Shoulder swing still carries the lower panel")
    require(np.max(new_peak[1:])<np.max(old_peak[1:]),"Larger single-frame swing")
    require(new_bend>1. and old_bend>1.,"Need actual curvature changes during the run")
    print("EMBODY_STRIDE PASS matched sprint, shoulder seam and independent cloth motion")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control",type=Path)
    parser.add_argument("trial",type=Path)
    args = parser.parse_args()
    compare(args.control,args.trial)
