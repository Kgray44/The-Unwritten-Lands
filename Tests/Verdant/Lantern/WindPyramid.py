"""Independent multiscale source-projection motion diagnostic.

Tracks actual large motions missed by narrow Â±7px matching. Forward-backward
correlation and proper rigid fits remain required. Nearby visual occlusion
still invalidates attribution; this diagnostic never changes a release verdict.
"""
import numpy as np
from PIL import Image
from WindRendered import gray,patch_motion
from WindRenderedRigid import analyze,verdict

def scales(a):
    rows={1:a}
    im=Image.fromarray(np.clip(a,0,255).astype(np.uint8))
    for scale in (2,4):
        rows[scale]=np.asarray(im.resize((a.shape[1]//scale,a.shape[0]//scale),Image.Resampling.BILINEAR),dtype=np.float32)
    return rows

def match_point(a,b,x,y,pred,radius,patch,minimum=.83):
    half=patch//2;h,w=a.shape;dx,dy=pred
    cx,cy=x+dx,y+dy
    if min(x,y,cx-radius,cy-radius)<half or max(x,cx+radius)>=w-half or max(y,cy+radius)>=h-half:return None
    ref=a[y-half:y+half+1,x-half:x+half+1];sd=float(ref.std())
    if sd<5.:return None
    ref=(ref-ref.mean())/sd
    search=b[cy-half-radius:cy+half+radius+1,cx-half-radius:cx+half+radius+1]
    windows=np.lib.stride_tricks.sliding_window_view(search,(patch,patch)).reshape(-1,patch*patch)
    mean=windows.mean(axis=1);sigma=windows.std(axis=1);valid=sigma>=5.
    if np.count_nonzero(valid)<2:return None
    corr=np.full(len(windows),-2.,dtype=np.float32)
    corr[valid]=np.mean((windows[valid]-mean[valid,None])*ref.reshape(1,-1),axis=1)/sigma[valid]
    best=int(np.argmax(corr));side=2*radius+1;offy,offx=best//side-radius,best%side-radius
    ys,xs=np.indices((side,side))
    separated=(abs(xs.reshape(-1)-radius-offx)+abs(ys.reshape(-1)-radius-offy)>2)&valid
    runner=float(np.max(corr[separated])) if np.any(separated) else -1.
    confidence=float(corr[best])
    if confidence<minimum or confidence-runner<.025 or max(abs(offx),abs(offy))==radius:return None
    return dx+offx,dy+offy,confidence

def coarse_motion(a,b,box,new_step=24):
    a_levels,b_levels=scales(a),scales(b)
    x0,y0,x1,y1=box;result=[]
    step=min(new_step,max(8,min(x1-x0,y1-y0)//5))
    for y in range(y0+8,y1-8,step):
        for x in range(x0+8,x1-8,step):
            predicted=(0,0);match=None
            for scale,radius,patch,threshold in ((4,16,9,.76),(2,5,11,.79),(1,5,15,.83)):
                # Search coarse absolute displacement, then refine the same
                # actual correspondence progressively at original resolution.
                match=match_point(a_levels[scale],b_levels[scale],round(x/scale),round(y/scale),predicted,radius,patch,threshold)
                if match is None:break
                predicted=(match[0]*2,match[1]*2)
            if match is None:continue
            dx,dy,confidence=match
            reverse=match_point(b,a,x+dx,y+dy,(-dx,-dy),4,15,.83)
            if reverse is None or abs(reverse[0]+dx)>1 or abs(reverse[1]+dy)>1:continue
            result.append((x,y,dx,dy,min(confidence,reverse[2])))
    return result

def pair(first,second,bands):
    a,b=gray(first),gray(second)
    matches={}
    for name,box in bands.items():
        narrow=patch_motion(a,b,box,radius=7)
        # Never substitute coarse flow for the anchored root stability test.
        if name=="root":matches[name]=narrow;continue
        wide=coarse_motion(a,b,box)
        # Keep one actual correspondence per source patch. Prefer measured
        # wide matches at that source point, otherwise narrow corroboration.
        selected={(r[0],r[1]):r for r in narrow}
        for r in wide:
            near=[key for key in selected if abs(key[0]-r[0])<=3 and abs(key[1]-r[1])<=3]
            for key in near:del selected[key]
            selected[(r[0],r[1])]=r
        matches[name]=list(selected.values())
    result=analyze(matches)
    if result["status"]=="MEASURED":
        result["total_motion_p90_px"]={k:float(np.percentile(np.hypot(np.asarray(v)[:,2],np.asarray(v)[:,3]),90)) for k,v in matches.items()}
    return result
