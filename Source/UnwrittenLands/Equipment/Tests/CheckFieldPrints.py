"""Inspect the six explicit -FieldOptics outputs. No directory scan or file changes."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image


def measure(path):
    with Image.open(path) as image:
        assert image.format=="PNG"
        image.verify()
    with Image.open(path) as image:
        frame = np.asarray(image.convert("RGB"),dtype=np.float32)/255.
    linear = np.where(frame<=.04045,frame/12.92,((frame+.055)/1.055)**2.4)
    y = linear @ np.array([.2126,.7152,.0722])
    energy = np.mean(np.abs(np.diff(y,axis=0)))+np.mean(np.abs(np.diff(y,axis=1)))
    channels = linear.mean(axis=(0,1))
    assert np.isfinite(y).all() and np.ptp(y)>.05
    print(path.name,frame.shape[:2],"mean Y",round(y.mean(),5),"red/blue",
          round(float(channels[0]/max(1e-7,channels[2])),4),"gradient",round(energy,6))
    return y,channels,energy


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prints",nargs=6,type=Path,help="base +1EV 3200K 75mm near reset")
    parser.add_argument("--focus-only",type=Path,help="75 mm near focus at f/4 before widening the aperture")
    args = parser.parse_args()
    paths = args.prints
    assert len({p.resolve() for p in paths})==6
    base,plus,white,zoom,near,reset = [measure(path) for path in paths]
    assert all(row[0].shape==base[0].shape for row in (plus,white,zoom,near,reset))
    assert plus[0].mean()>max(base[0].mean(),reset[0].mean())*1.1
    assert abs(np.log((white[1][0]/white[1][2])/(base[1][0]/base[1][2])))>.05
    assert near[2]<zoom[2]*.85
    if args.focus_only:
        assert args.focus_only.resolve() not in {p.resolve() for p in paths}
        focus = measure(args.focus_only)
        assert focus[0].shape==base[0].shape
        assert focus[2]<zoom[2]*.85, "Nearer focus should soften the distant scene at fixed f/4"
        assert near[2]<focus[2]*.9, "Wider aperture should further soften distant detail at fixed focus"
        print("PASS independent focus and aperture response at 75 mm")
    print("PASS brighter exposure, changed white balance, lower near-focus detail. Live scene, no absolute calibration.")
