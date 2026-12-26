"""Private native rendered wind evidence: independent textured patch motion.
Fixed-camera screenshots and explicit reviewed source-tree crops only. Pixel
motion can include shadows/occlusion; it is NOT CPU bone-position proof.
The native source material/transform logs and actual visual review are required.
"""
from pathlib import Path
import json,sys
import numpy as np
from PIL import Image

def gray(path):
    with Image.open(path) as im:return np.asarray(im.convert("L"),dtype=np.float32)

def patch_motion(a,b,box,step=24,radius=7,patch=15):
    assert a.shape==b.shape
    x0,y0,x1,y1=box;hy,hx=a.shape
    assert 0<=x0<x1<=hx and 0<=y0<y1<=hy
    half=patch//2; safe=half+radius; results=[]
    step=min(step,max(6,min(x1-x0,y1-y0)//4))
    for y in range(max(safe,y0+half),min(hy-safe,y1-half),step):
        for x in range(max(safe,x0+half),min(hx-safe,x1-half),step):
            v=a[y-half:y+half+1,x-half:x+half+1]
            sd=float(v.std())
            if sd<8.:continue
            v=(v-v.mean())/sd
            search=b[y-half-radius:y+half+radius+1,x-half-radius:x+half+radius+1]
            candidates=np.lib.stride_tricks.sliding_window_view(search,(patch,patch)).reshape(-1,patch*patch)
            means=candidates.mean(axis=1);sigma=candidates.std(axis=1)
            valid=sigma>=8.
            corr=np.full(len(candidates),-2.,dtype=float)
            centered=candidates[valid]-means[valid,None]
            corr[valid]=np.mean(centered*v.reshape(1,-1),axis=1)/sigma[valid]
            if np.count_nonzero(valid)<2:continue
            best=int(np.argmax(corr));score=float(corr[best]);side=2*radius+1
            dy,dx=best//side-radius,best%side-radius
            ys,xs=np.indices((side,side))
            separated=(abs(xs.reshape(-1)-radius-dx)+abs(ys.reshape(-1)-radius-dy)>2)&valid
            runner=float(np.max(corr[separated])) if np.any(separated) else -1.
            if score<.83 or score-runner<.035 or max(abs(dx),abs(dy))==radius:continue
            results.append((x,y,dx,dy,score))
    return results

def summarize(rows):
    if len(rows)<4:return {"status":"INSUFFICIENT_TEXTURE","patches":len(rows)}
    r=np.asarray(rows,dtype=float);v=r[:,2:4];mag=np.linalg.norm(v,axis=1);median=np.median(v,axis=0)
    return {"status":"MEASURED","patches":len(rows),"median_motion_px":float(np.median(mag)),
        "p90_motion_px":float(np.percentile(mag,90)),"median_dx_dy":median.tolist(),
        "nonrigid_residual_p90_px":float(np.percentile(np.linalg.norm(v-median,axis=1),90)),
        "median_correlation":float(np.median(r[:,4]))}

def inspect(first,second,regions):
    a,b=gray(first),gray(second)
    assert set(regions)=={"root","trunk","crown_left","crown_right"}
    return {name:summarize(patch_motion(a,b,box)) for name,box in regions.items()}

def native_regions(project):
    """Use exact native projection, not an automatically selected moving area."""
    w,h=map(int,project[6].split(","))
    root,top,left,right=[[float(x) for x in project[i].split(",")] for i in range(2,6)]
    # Perspectively projected root and top may not both fit the screen.
    # Clamp fixed normalized bands; reject unobservable out-of-frame trees.
    tx,ty=top;rx,ry=root;vertical=abs(ry-ty);width=abs(right[0]-left[0])
    if vertical<35 or width<24:raise ValueError("Native specimen too small for meaningful motion witness")
    def box(cx,cy,hx,hy):
        b=(max(0,int(cx-hx)),max(0,int(cy-hy)),min(w,int(cx+hx)),min(h,int(cy+hy)))
        if b[2]-b[0]<22 or b[3]-b[1]<22:raise ValueError("Native projected specimen band outside frame")
        return b
    def mid(f):return tx*f+rx*(1.-f),ty*f+ry*(1.-f)
    cx,cy=mid(.12);r=box(cx,cy,max(13,width*.08),max(15,vertical*.10))
    cx,cy=mid(.42);t=box(cx,cy,max(15,width*.12),max(18,vertical*.15))
    cx,cy=mid(.72);spread=max(14,width*.24);horiz=max(15,width*.22);vert=max(18,vertical*.19)
    return {"root":r,"trunk":t,"crown_left":box(cx-spread,cy,horiz,vert),"crown_right":box(cx+spread,cy,horiz,vert)}


def report(manifest):
    path=Path(manifest); data=json.loads(path.read_text(encoding="utf-8"));results=[]
    for row in data["witnesses"]:
        if row.get("source_asset","").startswith(("/Game/BlackAlder/","/Game/Megaplant_Library/")) is False:
            raise ValueError("Exact source species asset required")
        for state in ("calm","breeze"):
            images=row[state]
            if len(images)<3:raise ValueError("At least 3 fixed-camera native frames per state required")
            for first,second in zip(images,images[1:]):
                results.append({"source_asset":row["source_asset"],"state":state,
                    "first":first,"second":second,"regions":inspect(path.parent/first,path.parent/second,row["regions"])})
    return {"witnesses":results,"caution":"Rendered patches are corroboration; native source material/transform and visual review remain required."}

if __name__=="__main__": print(json.dumps(report(sys.argv[1]),indent=2))
