"""Separate native image differential-motion witness removing rigid 2D motion.
Exact target-tree projected ROIs are still image evidence, not segmentation
or CPU bone positions. A rotation about a stationary tree root is not enough.
"""
from pathlib import Path
import hashlib,json,sys
import numpy as np
from WindRendered import gray,patch_motion,native_regions

BANDS=("root","trunk_low","trunk_high","crown_left","crown_right")

def projected_bands(project):
    regions=native_regions(project)
    w,h=map(int,project[6].split(","))
    root,top,left,right=[[float(x) for x in project[i].split(",")] for i in range(2,6)]
    rx,ry=root;tx,ty=top;vertical=abs(ry-ty);width=abs(right[0]-left[0])
    def trunk(f):
        cx=tx*f+rx*(1.-f);cy=ty*f+ry*(1.-f)
        hx=max(13,width*.08);hy=max(14,vertical*.105)
        box=(max(0,int(cx-hx)),max(0,int(cy-hy)),min(w,int(cx+hx)),min(h,int(cy+hy)))
        if box[2]-box[0]<22 or box[3]-box[1]<22:raise ValueError("Native projected trunk band outside frame")
        return box
    return {"root":regions["root"],"trunk_low":trunk(.27),"trunk_high":trunk(.51),
            "crown_left":regions["crown_left"],"crown_right":regions["crown_right"]}


def transform_fit(points):
    """Robust weighted 2D proper rotation+translation from matched patches."""
    v=np.asarray(points,dtype=float)
    if len(v)<6:raise ValueError("Insufficient native correspondences")
    p=v[:,:2];q=p+v[:,2:4];confidence=np.clip(v[:,4],.01,1.)
    if np.max(np.linalg.norm(p-p.mean(axis=0),axis=1))<5:
        raise ValueError("Degenerate native correspondence geometry")
    w=confidence.copy()
    for _ in range(7):
        origin=np.average(p,axis=0,weights=w);target=np.average(q,axis=0,weights=w)
        x=p-origin;y=q-target
        dot=np.sum(w*(x[:,0]*y[:,0]+x[:,1]*y[:,1]))
        cross=np.sum(w*(x[:,0]*y[:,1]-x[:,1]*y[:,0]))
        angle=np.arctan2(cross,dot);c,s=np.cos(angle),np.sin(angle)
        R=np.array([[c,-s],[s,c]])
        t=target-R@origin
        residual=np.linalg.norm(q-(p@R.T+t),axis=1)
        # Bounded robust fit prevents a few foliage/occlusion outliers from
        # changing the model of bulk rigid movement.
        scale=max(.65,1.4826*float(np.median(abs(residual-np.median(residual)))))
        w=confidence*np.minimum(1.,(2.5*scale)/np.maximum(.001,residual))
    return R,t,float(angle)

def residuals(points,model):
    v=np.asarray(points,dtype=float);R,t,_=model
    p=v[:,:2];q=p+v[:,2:4]
    return np.linalg.norm(q-(p@R.T+t),axis=1)

def analyze(matches):
    counts={name:len(matches.get(name,[])) for name in BANDS}
    if any(counts[x]<6 for x in BANDS):return {"status":"INSUFFICIENT_TEXTURE","matches":counts}
    bands={k:np.asarray(matches[k],dtype=float) for k in BANDS}
    # Fit rigid model to all bands and a separate root/trunk anchor model;
    # a pure pivot about root is absorbed by both, not called branch motion.
    try:
        global_model=transform_fit(np.vstack(list(bands.values())))
        anchor_model=transform_fit(np.vstack([bands["root"],bands["trunk_low"],bands["trunk_high"]]))
    except ValueError:
        return {"status":"INSUFFICIENT_TEXTURE","matches":counts}
    def stats(model):
        return {k:{"median_px":float(np.median(residuals(rows,model))),
                   "p90_px":float(np.percentile(residuals(rows,model),90))} for k,rows in bands.items()}
    g=stats(global_model);a=stats(anchor_model)
    root_motion=float(np.median(np.linalg.norm(bands["root"][:,2:4],axis=1)))
    return {"status":"MEASURED","matches":counts,"global_residuals":g,"anchored_residuals":a,
            "root_median_motion_px":root_motion,
            "global_rotation_degrees":float(np.degrees(global_model[2])),
            "anchor_rotation_degrees":float(np.degrees(anchor_model[2])),
            "global_translation_px":global_model[1].tolist(),"anchor_translation_px":anchor_model[1].tolist()}

def pair(first,second,crops,radius=7):
    a,b=gray(first),gray(second)
    assert set(crops)==set(BANDS)
    return analyze({name:patch_motion(a,b,crops[name],radius=radius) for name in BANDS})

def verdict(calm,breeze):
    # Compare fixed camera calm baseline and breeze; each visible crown half
    # must carry real differential local deformation, not a global pivot.
    c=[x for x in calm if x["status"]=="MEASURED"];b=[x for x in breeze if x["status"]=="MEASURED"]
    if not c or not b:return "INSUFFICIENT_TEXTURE"
    calm_root=max(x["root_median_motion_px"] for x in c)
    if max(x["root_median_motion_px"] for x in b)>max(1.,calm_root+1.):return "ROOT_NOT_STABLE"
    for name in ("crown_left","crown_right"):
        for metric in ("global_residuals","anchored_residuals"):
            base=max(x[metric][name]["p90_px"] for x in c)
            motion=max(x[metric][name]["p90_px"] for x in b)
            # Quantized pixel texture correspondence makes subpixel residual
            # untrustworthy; demand >1.25px and >0.5px above calm.
            if motion<=max(1.25,base+.5):return "RIGID_OR_UNMEASURED_CROWN"
    return "DIFFERENTIAL_CROWN_MOTION_OBSERVED"

def inspect_proof(proof_path):
    source=json.loads(Path(proof_path).read_text(encoding="utf-8"));profile=Path(source["profile"]).resolve()
    results=[]
    for index,row in enumerate(source.get("results",[])):
        if not row.get("regions") or len(row.get("frames",[]))!=6:
            results.append({"asset":row["asset"],"status":"INSUFFICIENT_TEXTURE"});continue
        frames=[]
        for frame in row["frames"]:
            path=Path(frame["path"]).resolve()
            if not path.is_relative_to(profile):raise ValueError("Native private image escaped profile")
            with path.open("rb") as f:
                if hashlib.file_digest(f,"sha256").hexdigest()!=frame["sha256"]:raise ValueError("Native screenshot identity changed")
            frames.append(path)
        projections=source.get("native",{}).get("projections",[])
        if len(projections)<=2*index or projections[2*index][0]!=row["asset"]:
            results.append({"asset":row["asset"],"status":"INSUFFICIENT_TEXTURE","reason":"Native source projection unavailable"});continue
        try:crops=projected_bands(projections[2*index])
        except ValueError as exc:
            results.append({"asset":row["asset"],"status":"INSUFFICIENT_TEXTURE","reason":str(exc)});continue
        states={k:[pair(a,b,crops) for a,b in zip(part,part[1:])]
                for k,part in (("calm",frames[:3]),("breeze",frames[3:]))}
        results.append({"asset":row["asset"],"status":verdict(states["calm"],states["breeze"]),"pairs":states,"regions":crops})
    return {"original_status":source["status"],"results":results,
            "policy":"Independent proper rigid fit; does not retroactively change the original native gate verdict."}
if __name__=="__main__":print(json.dumps(inspect_proof(sys.argv[1]),indent=2))
