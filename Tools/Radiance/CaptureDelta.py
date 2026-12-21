"""Historical 167LiveB vs 168Walk. Do not mix these shots with 60 Hz AA trials."""
import argparse
from pathlib import Path
import numpy as np
from PIL import Image

import CaptureBlur as cb
import CrystalWalk as cw


def zones(y):
    if y.shape!=(900,1600):
        raise ValueError("expected 900p")
    y=y[60:870,10:1590]
    dx=y[1:,1:]-y[1:,:-1]
    dy=y[1:,1:]-y[:-1,1:]
    z=np.sqrt(dx*dx+dy*dy)
    def sides(a):
        return np.hstack((a[:,:300],a[:,-300:]))
    return np.array([np.percentile(v,90) for v in
                     [sides(z),sides(z[-210:]),abs(sides(dx)),abs(sides(dy)),z[260:520,660:920],z]])


def check(root):
    new=cw.Sequence(root,"ForestLight168Walk",24,False)
    old=(root/"Evidence/ForestLight167LiveB.log").read_text(errors="replace")
    shots,h,v,_=cb.audit(old,archive=True)
    if (new.shots!=shots or new.config!=("0,0,1336,751","0,0,1600,900","4","200.00","16.0")
        or "WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890 " not in old
        or "UPLANDS digest=845b1ddb " not in old):
        raise ValueError("historical configuration changed")
    for name,samples in new.weather.items():
        original=[(f,tuple(sorted((k,val) for k,val in r.items() if k!="id")))
                  for f,r in cw.ticks(old,name) if min(shots)-24<=f<=max(shots)+24]
        if original!=samples or len(samples)!=32:
            raise ValueError("different "+name)
    cloth=cb.rows(old,"MOTION_CLOTH",min(shots)-1,max(shots)+1)
    changes=np.array([[float(cloth[f][k]) for k in ("wx","wy","gust","wet")] for f in cloth])
    changes-=np.array([new.wind[f] for f in cloth],float)
    if np.any(changes[:,[0,1,3]]!=0):
        raise ValueError("different base wind or wetness")
    gains=[]
    for f,(n,_,_) in shots.items():
        if (float(h[f]["vx"])!=(430 if 3<=n<=6 else 0)
            or any(h[f][k]!=new.host[f][k] for k in h[f] if k not in ("view","requested"))
            or any(v[f][k]!=new.view[f][k] for k in v[f] if k not in ("time","exposure","luminance","blur"))):
            raise ValueError(f"different motion or raster at {f}")
        gains.append(abs(float(new.view[f]["exposure"])/float(v[f]["exposure"])-1))
    print("max relative gain difference",round(max(gains),6),
          "cloth gust differences",np.count_nonzero(changes[:,2]),"of",len(changes),
          "max",round(abs(changes[:,2]).max(),5))
    return shots


def read(root,key,n):
    path=root/"Tests"/("BookRoute-ForestLight"+key)/"Saved/Screenshots/WindowsEditor"/f"ScreenShot{n:05d}.png"
    with Image.open(path) as im:
        if im.size!=(1600,900) or im.format!="PNG" or im.mode not in ("RGB","RGBA"):
            raise ValueError("unexpected PNG")
        return zones(np.asarray(im)[:,:,:3].astype(np.float32) @ np.array([.2126,.7152,.0722],np.float32))


def main(root):
    shots=check(root)
    print("p90 SDR gradient in sides, lower sides, side X, side Y, centre, full inset")
    results={True:[],False:[]}
    for f,(n,_,_) in shots.items():
        a,b=(read(root,k,n) for k in ("167LiveB","168Walk"))
        if np.min(a)<=0:
            raise ValueError("missing contrast")
        results[3<=n<=6].append(b/a)
        print(f,n,np.round(a,2),np.round(b,2))
    for moving,ratios in results.items():
        print("walking" if moving else "stopped",len(ratios),"median paired ratios",np.round(np.median(ratios,0),4))
    print("Separate historical builds and small gust/meter differences. Capture comparison only.")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root",type=Path,default=Path("D:/UnwrittenLands"))
    main(p.parse_args().root)
