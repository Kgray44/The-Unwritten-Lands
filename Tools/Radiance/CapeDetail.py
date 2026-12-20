"""RQ01 consecutive output detail along the actual cloth track. No image edits."""
import argparse
from collections import Counter
import hashlib
import math
from pathlib import Path
import re
import statistics

import numpy as np
from PIL import Image

import CapePair


def sample(im, xy, radius=4):
    """Sample a square of weighted RGB codes about a no-jitter, pixel-centred point."""
    x,y = (v-.5 for v in xy)
    i,j = math.floor(x),math.floor(y)
    if min(i,j)<radius or i+radius+1>=im.width or j+radius+1>=im.height:
        raise ValueError("offscreen sample")
    # Restrict numerical processing to the measured neighbourhood.
    data = np.asarray(im.crop((i-radius,j-radius,i+radius+2,j+radius+2)))[:,:,:3]
    code = data @ np.array([.2126,.7152,.0722])
    u,v = x-i,y-j
    rows = (1-u)*code[:,:-1] + u*code[:,1:]
    return (1-v)*rows[:-1] + v*rows[1:]


def detail(a,b):
    """Cosine of signed gradients, plus contrast to expose the flat-image failure case."""
    if a.ndim!=2 or a.shape!=b.shape or min(a.shape)<3:
        raise ValueError("different or empty samples")
    def edges(p):
        return np.stack([p[1:-1,2:]-p[1:-1,:-2],p[2:,1:-1]-p[:-2,1:-1]])*.5
    x,y = edges(a),edges(b)
    prev,now = (float(np.sqrt(np.mean(e**2))) for e in (x,y))
    corr = float(np.mean(x*y))/(prev*now) if min(prev,now)>0 else None
    return corr,prev,now


def load(root, run, frames, trial):
    if not re.fullmatch(r"[\w-]+",run):
        raise ValueError("expected run name")
    text = (root/"Evidence"/(run+".log")).read_text(encoding="utf-8-sig",errors="replace")
    route = CapePair.load(text,frames,trial)
    shots = re.findall(r'Tracing Screenshot "Motion(\d+)" taken with size: (\d+) x (\d+)',text)
    if [int(f) for f,w,h in shots if int(f) in frames]!=list(frames):
        raise ValueError("missing, repeated or reordered screenshots")
    sizes = {int(f):(int(w),int(h)) for f,w,h in shots}
    folder = root/"Tests"/("BookRoute-"+run)/"Saved/Screenshots/WindowsEditor"
    return route,folder,sizes


def measure(run, trial, frames):
    route,folder,sizes = run
    result = {tag:[] for tag in CapePair.TAGS}
    rejected = {tag:Counter() for tag in result}
    prior = {}
    digest = hashlib.sha256()
    for f in frames:
        size = tuple(map(int,route["setup"][f][1][0].split(",")))
        if size!=(0,0,*sizes[f]):
            raise ValueError("unexpected primary rect")
        path = folder/f"Motion{f:05d}.png"
        curr = {}
        with path.open("rb") as raw:
            digest.update(hashlib.file_digest(raw,"sha256").digest())
            raw.seek(0)
            with Image.open(raw) as im:
                if im.format!="PNG" or im.mode not in ("RGB","RGBA") or im.size!=sizes[f]:
                    raise ValueError(f"unexpected output {path.name}")
                for tag,track in route["groups"].items():
                    r = track.get(f)
                    if not r:
                        rejected[tag]["untracked"]+=1
                        continue
                    curr[tag] = sample(im,r["xy"])
                    if r["status"]!="vector" or r["flex"]<.5 or tag not in prior:
                        rejected[tag]["unqualified"]+=1
                        continue
                    if trial and r["submission"]["state"]!="matched":
                        rejected[tag]["submission"]+=1
                        continue
                    xy = np.subtract(r["xy"],r["full"])
                    if math.dist(track[f-1]["xy"],xy)>.001:
                        raise ValueError("wrong previous projection")
                    corr,p,q = detail(prior[tag],curr[tag])
                    if min(p,q)<1:
                        rejected[tag]["flat"]+=1
                        continue
                    result[tag].append((f,r["flex"],corr,q))
        prior=curr
    print(folder.parent.parent.parent.name,"ordered PNG digest",digest.hexdigest())
    for tag,items in result.items():
        print(tag,dict(rejected[tag]))
        for low,high in ((.5,math.inf),(.5,2),(2,5),(5,10),(10,math.inf)):
            rows = [(c,q) for f,d,c,q in items if low<=d<high]
            if rows:
                c,q=zip(*rows)
                print(f"  {low:g}-{high:g}px n={len(rows)} edgeCos50={statistics.median(c):.4f} "
                      f"rms50={statistics.median(q):.4f}")
    return result


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("root",type=Path)
    cli.add_argument("control")
    cli.add_argument("trial")
    cli.add_argument("--first",type=int,default=958)
    cli.add_argument("--last",type=int,default=1245)
    args=cli.parse_args()
    if not 0<args.first<args.last:
        cli.error("choose consecutive positive frames")
    frames=range(args.first,args.last+1)
    a=load(args.root,args.control,frames,False)
    b=load(args.root,args.trial,frames,True)
    CapePair.compare(a[0],b[0])
    measure(a,False,frames)
    measure(b,True,frames)
