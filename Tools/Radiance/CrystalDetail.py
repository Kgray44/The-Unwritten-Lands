"""Delivered SDR edge measurements on the closed 168 walk, in output pixels.

At the stop the left edge of the right-hand dark trunk sweeps over a sunlit
rock face. Measure its 10-90% crossing and the deficit on the revealed side.
Other regions include occlusions and wind. These metrics alone cannot prove
ghosting or rank AA methods. Retain all clips for inspection at normal speed.
"""
import argparse
from pathlib import Path
import numpy as np

import CrystalWalk as cw
import CrystalSites as cs


def crossing(row):
    """First substantial light-to-dark edge. Interpolate distinct level crossings."""
    drops = np.flatnonzero((row[:-1] >= 158) & (row[1:] < 158))
    for x in drops:
        if x < 7 or x+7 >= len(row):
            continue
        high = np.median(row[x-6:x-3])
        low = np.median(row[x+4:x+7])
        if high < 180 or low > 135 or high-low < 75:
            continue
        v = (high-row[x-4:x+6])/(high-low)
        def at(level):
            i = np.flatnonzero((v[:-1] < level) & (v[1:] >= level))
            if not len(i) or (level==.5 and len(i)!=1):
                return None
            # Use the crossings nearest the single middle transition.
            # Bark variation behind the first dark band is a different edge.
            j = i[-1] if level<.5 else i[0]
            return j+(level-v[j])/(v[j+1]-v[j])
        a, d, b, e, c = map(at,(.1,.2,.5,.8,.9))
        if None in (a,d,b,e,c) or not a < d < b < e < c or b < 3:
            continue
        # Signed fraction of local contrast at two pixels behind the edge.
        return x-4+b, c-a, e-d, np.interp(b-2,np.arange(len(v)),v), high-low
    return None


def trunk(rgb):
    strip = rgb[406:427,1050:1100] @ np.array([.2126,.7152,.0722])
    pts = np.array([p for row in strip if (p:=crossing(row)) is not None])
    if len(pts):
        pts = pts[abs(pts[:,0]-np.median(pts[:,0]))<=1.5]
    if len(pts) < 10:
        raise ValueError("insufficient trunk edge support")
    pos, width, core, trail, contrast = np.median(pts,axis=0)
    if not 12 < pos < 39:
        raise ValueError("different trunk")
    return pos+1050, width, core, trail, contrast, len(pts)


def read(clip):
    _,check = cs.samples(clip)
    print(clip.key,"projection checks",len(check),"max error",round(max(check),5))
    edges = {}
    def inspect(f,rgb):
        if f>=1608:
            edges[f]=trunk(rgb)
    windows = {}
    for values in clip.frames(inspect):
        r=dict(zip(cw.COLUMNS,values))
        f,tag = r["frame"],r["tag"].split("_")[0]
        if f<=1006:
            if tag not in ("Hem","HemRight","HemInner") or (r["bound"],r["pair"])!=("1","1"):
                raise ValueError("unbound or discontinuous cape")
        if (f,tag) in windows:
            raise ValueError("duplicate region")
        windows[f,tag]=r
    if len(windows)!=486 or len(edges)!=48:
        raise ValueError("incomplete detail samples")
    if np.max(np.abs(np.diff([p[0] for p in edges.values()]))) > 3:
        raise ValueError("lost edge")
    return windows,edges


def compare(a,b,axis):
    cw.paired(a,b,axis)
    if set(a.wind)!=set(a.view) or set(b.wind)!=set(b.view):
        raise ValueError("incomplete wind record")
    for f in a.clock:
        if axis in ("tsr","fog") and a.view[f]["jitter"] != b.view[f]["jitter"]:
            raise ValueError(f"unmatched jitter at {f}")
        if a.view[f]["dofQuality"]!="0" or b.view[f]["dofQuality"]!="0":
            raise ValueError("unexpected depth of field")
        if axis=="tsr" and a.view[f]["aa"]!="4":
            raise ValueError("inactive TSR")
        if axis=="fog" and a.clock[f]["fog"]!="1":
            raise ValueError("inactive fog reprojection")


def report(clips):
    results=[read(c) for c in clips]
    if len(results)==2:
        a,b=results
        if a[0].keys()!=b[0].keys():
            raise ValueError("unpaired windows")
        for k,r in a[0].items():
            s=b[0][k]
            if max(abs(r[d]-s[d]) for d in ("outX","outY"))>.02:
                raise ValueError(f"unmatched subject at {k}")
        shift=max(abs(a[1][f][0]-b[1][f][0]) for f in a[1])
        if shift>1:
            raise ValueError("trunk edge misregistration")
        print("max trunk shift px",round(shift,3))
    bands=(("cape",953,1006),*cs.bands(clips[0]))
    print("SDR medians per arm in argument order. Paired deltas use the same frame.")
    for name,lo,hi in bands:
        fs=range(lo,hi+1)
        print(name,lo,hi)
        def line(key,values):
            x=np.array(values)
            out=np.median(x,axis=1)
            print(key,np.round(out,4).tolist(),end="")
            if len(x)==2:
                d=x[1]-x[0]
                print(" delta p10/50/90",np.round(np.percentile(d,[10,50,90],axis=0).T,4).tolist(),end="")
            print()
        for tag in (("Hem","HemRight","HemInner") if lo==953 else cw.SITES["walk"]):
            line(tag+" range80/edge90",[[[w[f,tag][k] for k in ("range80","edge90")] for f in fs]
                                     for w,_ in results])
        if lo>=1608:
            line("trunk 10-90/20-80/deficit/contrast",[[e[f][1:5] for f in fs] for _,e in results])


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("key")
    parser.add_argument("--compare")
    parser.add_argument("--axis",choices=("tsr","fog","aa","scale"),default="tsr")
    parser.add_argument("--root",type=Path,default=Path("D:/UnwrittenLands"))
    args=parser.parse_args()
    clips=[cw.Sequence(args.root,args.key,60)]
    if args.compare:
        clips.append(cw.Sequence(args.root,args.compare,60,args.axis!="scale"))
        compare(*clips,args.axis)
    report(clips)
