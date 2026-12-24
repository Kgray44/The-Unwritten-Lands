"""Fern-specific real LOD surface / rendered patch witness. Not GPU vertex proof."""
import math
import re
import numpy as np
from PIL import Image
import WindRendered as W

PATTERN=r"LANTERN_WIND_FERN_PROJECTION asset=(\S+) state=(\w+) lod=0 triangles=(\d+) contact=(\S+) fronds=(\S+)"
def points(raw):
    if raw=="none":return []
    out=[tuple(map(float,p.split(","))) for p in raw.split(";")]
    if any(len(p)!=2 or not all(map(math.isfinite,p)) or not (24<=p[0]<=1576 and 24<=p[1]<=876) for p in out):
        raise ValueError("Fern source surface point outside admitted frame")
    return out

def projection(text,asset,actual_contacts=None):
    rows=[r for r in re.findall(PATTERN,text) if r[0]==asset]
    if not rows:return None # pre-refinement receipts cannot become passes
    if len(rows)!=2 or [r[1] for r in rows]!=["calm","breeze"] or rows[0][2:]!=rows[1][2:]:
        raise ValueError("Fern same actual LOD source surface projections missing")
    count=int(rows[0][2])
    root=points(rows[0][3]);fronds=points(rows[0][4])
    if not 0<=count<=25000 or (not count and (root or fronds)):
        raise ValueError("Invalid fern source geometry")
    if actual_contacts is not None and root!=actual_contacts:raise ValueError("Fern contact witness disagrees with native soil-contact receipt")
    return {"source_triangles":count,"contact":root,"fronds":fronds}

def rgb(path):
    with Image.open(path) as im:return np.asarray(im.convert("RGB"),dtype=np.float32)

def leaf_mask(a):
    # Scene-color support, not a material-ID segmentation. Conservative
    # plant pigment rejects the orange/brown bare ground seen in receipt333.
    r,g,b=np.moveaxis(a,-1,0);total=np.maximum(r+g+b,1.)
    return (g-r>=-.025*total)&(g-b>=.045*total)&(g>=10.)

def supported(mask,x,y,root):
    if x<8 or y<8 or x>=mask.shape[1]-8 or y>=mask.shape[0]-8:return False
    # The actual projected center must lie on plant-colored pixels, and
    # enough local support must survive in both observed native frames.
    # Root stems may be thin: still require center and texture, not bare soil.
    return mask[y-1:y+2,x-1:x+2].mean()>=.55 and mask[y-5:y+6,x-5:x+6].mean()>=(.29 if root else .55)

def patch_pairs(a,b,ra,rb,points_,root):
    ma,mb=leaf_mask(ra),leaf_mask(rb);rows=[]
    # Unchanged correlation, texture, runner-up and edge-rejection rules.
    # Root search remains radius7; lateral leaves get a bounded larger
    # search to follow real displacement without dropping correspondences.
    radius=7 if root else 12
    for point in points_:
        x,y=map(round,point)
        if not supported(ma,x,y,root):continue
        if any(math.hypot(x-u[0],y-u[1])<=14 for u in rows):continue
        if not (radius+7<=x<a.shape[1]-radius-7 and radius+7<=y<a.shape[0]-radius-7):continue
        candidates=W.patch_motion(a,b,(x-7,y-7,x+8,y+8),step=24,radius=radius,patch=15)
        if not candidates:continue
        row=candidates[0]
        if row[:2]!=(x,y) or not supported(mb,x+row[2],y+row[3],root):continue
        rows.append(row)
    return W.summarize(rows) # never less than 4 independent textured patches

def one_pair(first,second,root,frond):
    a,b=W.gray(first),W.gray(second);ra,rb=rgb(first),rgb(second)
    if a.shape!=b.shape or a.shape!=(900,1600) or ra.shape!=rb.shape:
        raise ValueError("Exact 1600x900 matched fern frames required")
    return {"contact":patch_pairs(a,b,ra,rb,root,True),"frond":patch_pairs(a,b,ra,rb,frond,False)}

def measure(frames,source):
    if source is None or not source["source_triangles"]:
        return {"observed":False,"root_status":"MISSING_FERN_SOURCE_PROJECTION","frond_status":"MISSING_FERN_SOURCE_PROJECTION",
                "calm":None,"breeze":None,"root":None,"pairs":[]}
    if len(frames)!=6:raise ValueError("Six actual native fern frames required")
    pairs=[one_pair(a,b,source["contact"],source["fronds"]) for a,b in
           [(frames[0],frames[1]),(frames[1],frames[2]),(frames[3],frames[4]),(frames[4],frames[5])]]
    root_valid=all(p["contact"]["status"]=="MEASURED" for p in pairs)
    frond_valid=all(p["frond"]["status"]=="MEASURED" for p in pairs)
    calm=max(p["frond"]["p90_motion_px"] for p in pairs[:2]) if frond_valid else None
    breeze=max(p["frond"]["p90_motion_px"] for p in pairs[2:]) if frond_valid else None
    root=max(p["contact"]["p90_motion_px"] for p in pairs[2:]) if root_valid else None
    # Same original thresholds. No missing root or leaf patch is zero motion.
    observed=frond_valid and root_valid and breeze>=1.2 and breeze>=2*calm+.4 and root<=max(1.,.45*breeze)
    return {"observed":observed,"root_status":"ACTUAL_FERN_BASAL_SURFACE_PATCHES" if root_valid else "UNMEASURED_CONTACT_TEXTURE",
            "frond_status":"ACTUAL_LATERAL_FROND_PATCHES" if frond_valid else "UNMEASURED_FROND_TEXTURE",
            "calm":calm,"breeze":breeze,"root":root,"pairs":pairs}
