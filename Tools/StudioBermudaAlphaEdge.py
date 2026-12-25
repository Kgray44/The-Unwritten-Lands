"""Exact Bermuda source-pigment boundary diagnostic; no production asset writes.
All colors are existing neighboring source texels. No hue/brightness gain or alpha edits.
"""
from hashlib import sha256
from pathlib import Path
import numpy as np
from PIL import Image,ImageFilter
DIGESTS={'diff_2k.jpg':'30183c203739dee9812b70f21916fcdcd88719dcfe4fa3270d8ce208369ec933','alpha_2k.png':'2750b808598d2c4116e494c20065a2dbf7fba5a098c3ed445772ff6d02ec3d3c','arm_2k.png':'37459aacba589f937b2af51b6d1cc93ec4780c3c07f4790f93bf0d2b7c3b5402'}
OFFSETS=((-1,0),(0,-1),(0,1),(1,0),(-1,-1),(-1,1),(1,-1),(1,1))
def luminance(rgb):
    v=rgb.astype(np.float32)/255.
    v=np.where(v<=.04045,v/12.92,((v+.055)/1.055)**2.4)
    return v@np.array([.2126,.7152,.0722],np.float32)
def interior(mask):
    return np.asarray(Image.fromarray(mask.astype(np.uint8)*255).filter(ImageFilter.MinFilter(3)))>0
def apply_neighbors(rgb,assigned,target):
    """Deterministic nearest-in-priority 8-neighbor actual stored donor; no wrap."""
    h,w=assigned.shape;out=rgb.copy();filled=np.zeros_like(assigned)
    for dy,dx in OFFSETS:
        y0,y1=max(0,-dy),min(h,h-dy);x0,x1=max(0,-dx),min(w,w-dx)
        d=np.s_[y0:y1,x0:x1];s=np.s_[y0+dy:y1+dy,x0+dx:x1+dx]
        eligible=target[d]&assigned[s]&~filled[d]
        out[d][eligible]=rgb[s][eligible];filled[d]|=eligible
    return out,filled
def candidate(rgb,alpha,repair_edge=False,padding=8):
    if rgb.ndim!=3 or rgb.shape[2]!=3 or rgb.dtype!=np.uint8 or alpha.shape!=rgb.shape[:2] or alpha.dtype!=np.uint8:raise ValueError('Exact RGB/alpha shape and bytes')
    if not isinstance(padding,int) or not 0<=padding<=8:raise ValueError('Bounded exterior padding only')
    mask=alpha>=85;inside=interior(mask);y=luminance(rgb)
    edge=mask&~inside&(y<.015)
    out=rgb.copy();repaired=np.zeros_like(mask)
    if repair_edge:
        out,repaired=apply_neighbors(out,inside&(y>=.04),edge)
    # Keep all admitted pigment except explicitly identified dark one-pixel boundary.
    assert np.array_equal(out[mask&~repaired],rgb[mask&~repaired])
    assert not (repaired&inside).any()
    assigned=mask.copy();padded=np.zeros_like(mask)
    for _ in range(padding):
        out,filled=apply_neighbors(out,assigned,~assigned)
        assigned|=filled;padded|=filled
        if not filled.any():break
    assert np.array_equal(out[~(repaired|padded)],rgb[~(repaired|padded)])
    return out,{'edge_dark_candidates':int(edge.sum()),'edge_repaired':int(repaired.sum()),'exterior_padded':int(padded.sum()),'opacity_untouched':True,'interior_pigment_untouched':True}
def stats(rgb,alpha,arm):
    mask=alpha>=85;inner=interior(mask);y=luminance(rgb)
    def row(m):
        return {'pixels':int(m.sum()),'linear_y_quantiles':np.percentile(y[m],[5,25,50,75,95]).tolist(),'dark_below_.015':float((y[m]<.015).mean()),'ao_quantiles':np.percentile(arm[:,:,0][m]/255.,[5,50,95]).tolist(),'roughness_quantiles':np.percentile(arm[:,:,1][m]/255.,[5,50,95]).tolist()}
    return {'opaque_fraction':float(mask.mean()),'opaque':row(mask),'one_pixel_eroded':row(inner)}
def load_exact(source):
    source=Path(source)
    files={k:source/('grass_bermuda_01_'+k) for k in DIGESTS}
    for name,p in files.items():
        if sha256(p.read_bytes()).hexdigest()!=DIGESTS[name]:raise ValueError('Exact source mismatch: '+name)
    rgb=np.asarray(Image.open(files['diff_2k.jpg']).convert('RGB'));alpha=np.asarray(Image.open(files['alpha_2k.png']).convert('L'));arm=np.asarray(Image.open(files['arm_2k.png']).convert('RGB'))
    if rgb.shape!=(2048,2048,3) or not np.isin(alpha,[0,255]).all():raise ValueError('Actual authored binary mask identity')
    return rgb,alpha,arm
if __name__=='__main__':
    import argparse,json
    p=argparse.ArgumentParser();p.add_argument('source');a=p.parse_args();rgb,alpha,arm=load_exact(a.source)
    out={'actual_source_sha256':DIGESTS,'original':stats(rgb,alpha,arm),'source_only':True,'native_qualified':False,'texture_written':False}
    for key,repair in (('pad_only',False),('pad_and_dark_edge_repair',True)):
        c,receipt=candidate(rgb,alpha,repair);out[key]={'stats':stats(c,alpha,arm),'candidate_raw_rgb_sha256':sha256(c.tobytes()).hexdigest(),**receipt}
    print(json.dumps(out,indent=2))