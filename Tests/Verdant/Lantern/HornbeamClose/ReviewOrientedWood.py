"""Supplemental actual thin-wood cross-sectional witness. Never admits an asset.

Only manually reviewed visible wood against sky/clear background is measured.
Normal-to-stem displacement is observable; axial displacement is not.
No invented source animation or material change.
"""
import argparse,hashlib,json,math
from pathlib import Path
import numpy as np
from PIL import Image

def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def require(ok,why):
    if not ok:raise ValueError(why)
def gray(p):
    with Image.open(p) as im:return np.asarray(im.convert('L'),dtype=np.float64)
def bilinear(a,x,y):
    i=np.floor(x).astype(int);j=np.floor(y).astype(int);u=x-i;v=y-j
    if np.any(i<0) or np.any(j<0) or np.any(i+1>=a.shape[1]) or np.any(j+1>=a.shape[0]):return None
    return (1-u)*(1-v)*a[j,i]+u*(1-v)*a[j,i+1]+(1-u)*v*a[j+1,i]+u*v*a[j+1,i+1]
def profile(a,center,tangent,offset=0.):
    u=np.asarray(tangent,dtype=float);u/=np.linalg.norm(u);n=np.array([-u[1],u[0]])
    x=np.arange(-4.,4.01,1.);y=np.arange(-11.,11.01,.5)+offset
    q=np.asarray(center)[None,None,:]+x[:,None,None]*u+ y[None,:,None]*n
    values=bilinear(a,q[:,:,0],q[:,:,1]);return None if values is None else np.median(values,axis=0)
def standard(p):
    return (p-p.mean())/max(float(p.std()),1.e-10)
def dark_stem(p):
    if p is None:return False
    # A true thin stem between two independently bright flanks. Reject leaves,
    # fuzzy/occluded center, and single edge against dark foliage.
    left=float(np.median(p[:8]));right=float(np.median(p[-8:]));center=float(np.min(p[16:29]));
    return min(left,right)-center>=30 and abs(left-right)<=35 and np.argmin(p)>=8 and np.argmin(p)<=36
def match(a,b,center,tangent):
    ref=profile(a,center,tangent)
    if not dark_stem(ref):return None
    base=standard(ref);offsets=np.arange(-8.,8.01,.25);scores=[]
    for d in offsets:
        v=profile(b,center,tangent,float(d));scores.append(float(np.mean(base*standard(v))) if dark_stem(v) else -2.)
    i=int(np.argmax(scores));score=scores[i]
    if i in (0,len(scores)-1) or score<.91:return None
    distant=max(v for j,v in enumerate(scores) if abs(j-i)>5)
    if score-distant<.025:return None
    # Reversible normal displacement. Axial/tangential motion is unmeasured.
    d=float(offsets[i]);u=np.asarray(tangent,float);u/=np.linalg.norm(u);n=np.array([-u[1],u[0]]);moved=np.asarray(center)+d*n
    back=profile(b,moved,tangent);base2=standard(back);rev=[]
    for z in offsets:
        v=profile(a,moved,tangent,float(z));rev.append(float(np.mean(base2*standard(v))) if dark_stem(v) else -2.)
    j=int(np.argmax(rev))
    if j in (0,len(rev)-1) or rev[j]<.91 or abs(d+offsets[j])>.75:return None
    return d,score
def segment(a,b,poly):
    points=[];total=0
    for lo,hi in zip(poly,poly[1:]):
        v=np.asarray(hi,float)-lo;length=float(np.linalg.norm(v));require(length>=12.,'Degenerate annotated wood span')
        u=v/length
        for t in np.arange(5.,length-5.,6.):
            total+=1;center=np.asarray(lo)+t*u;q=match(a,b,center,u)
            if q is not None:points.append({'center_px':list(map(float,center)),'normal_motion_px':q[0],'score':q[1]})
    if len(points)<8 or len(points)<.25*total:return {'status':'INSUFFICIENT_REVIEWED_STEM_SAMPLES','accepted':len(points),'attempted':total,'samples':points}
    z=np.asarray([p['normal_motion_px'] for p in points]);return {'status':'MEASURED_NORMAL_COMPONENT_ONLY','accepted':len(points),'attempted':total,'median_abs_motion_px':float(np.median(abs(z))),'p90_abs_motion_px':float(np.percentile(abs(z),90)),'signed_median_px':float(np.median(z)),'samples':points}
def inspect(folder,annotation,native_log):
    from Review import inspect as exact_native_capture
    folder=Path(folder);native_log=Path(native_log);original=exact_native_capture(folder,native_log);require(original["status"]=="MEASURED_CLOSE_NATIVE_PENDING_WOOD_ANNOTATION" and len(original["frames"])==36,"Exact genuine prior native capture required")
    view=int(annotation['view']);specimen=int(annotation['specimen']);require(annotation['manual_visible_wood_only'] is True,'Manual wood Review required')
    ref=folder/f'tree{specimen}-view{view}-state0-frame0-shadow0.png';require(sha(ref)==annotation['reference_sha256'],'Exact manually reviewed actual image changed')
    require(set(annotation['branches'])=={'a','b'},'Two independent real wood branches required');results={};hashes={}
    for shadow in (0,1):
        arms={}
        for state in (0,1):
            names=[folder/f'tree{specimen}-view{view}-state{state}-frame{i}-shadow{shadow}.png' for i in range(3)]
            images=[gray(p) for p in names];require(all(z.shape==(1536,1536) for z in images),'Actual source dimensions');hashes.update({p.name:sha(p) for p in names})
            arms[str(state)]=[{k:segment(a,b,p) for k,p in annotation['branches'].items()} for a,b in zip(images,images[1:])]
        results[str(shadow)]=arms
    # This is deliberately supplemental: no root/trunk, second azimuth,
    # repeat arm or rendered whole-specimen admission may be bypassed.
    return {'status':'SUPPLEMENTAL_THIN_WOOD_NORMAL_WITNESS_ONLY','accepted_native_motion':False,'release_eligible':False,'reference_sha256':annotation['reference_sha256'],'annotation':annotation,'native_log_sha256':sha(native_log),'actual_prior_capture_status':original['status'],'actual_image_sha256':hashes,'normal_components':results}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('folder',type=Path);p.add_argument('annotation',type=Path);p.add_argument('native_log',type=Path);p.add_argument('output',type=Path);a=p.parse_args();require(not a.output.exists(),'Fresh immutable output only');q=inspect(a.folder,json.loads(a.annotation.read_bytes()),a.native_log);a.output.write_text(json.dumps(q,indent=2),encoding='utf8')
