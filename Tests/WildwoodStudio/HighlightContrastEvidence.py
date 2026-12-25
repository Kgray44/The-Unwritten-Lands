"""Encoded-image metrics for matched actual SDR screenshots. Not radiometry.

ROIs must be manually identified from the matched real frames, independently
of which arm looks better. A leaf region cannot be substituted with sky.
"""
from pathlib import Path
from hashlib import sha256
from colorsys import rgb_to_hsv
from math import atan2, cos, sin, pi
from PIL import Image, ImageDraw

REQUIRED_ROIS = {'sunlit_leaf', 'shade_leaf', 'ground', 'deep_shadow', 'sky_highlight', 'sunshaft'}

def require(ok,msg):
    if not ok: raise ValueError(msg)

def digest(path): return sha256(Path(path).read_bytes()).hexdigest()

def measure_pixels(pixels):
    require(len(pixels)>=128, 'Need enough annotated actual pixels')
    y=[];chroma=[];hues=[];clipped=0
    for rr,gg,bb in pixels:
        r,g,b=rr/255,gg/255,bb/255
        y.append(.2126*r+.7152*g+.0722*b)
        h,s,v=rgb_to_hsv(r,g,b); c=max(r,g,b)-min(r,g,b);chroma.append(c)
        if c>=.04: hues.append((h*2*pi,c))
        clipped+=max(rr,gg,bb)==255
    def q(values,f):
        a=sorted(values);return a[int((len(a)-1)*f)]
    hue=(atan2(sum(w*sin(h) for h,w in hues),sum(w*cos(h) for h,w in hues))*180/pi)%360 if hues else None
    return {'count':len(y),'encoded_luma_p10':q(y,.1),'encoded_luma_p50':q(y,.5),'encoded_luma_p90':q(y,.9),
        'encoded_local_range_p90_p10':q(y,.9)-q(y,.1),'encoded_chroma_p50':q(chroma,.5),'encoded_hue_chroma_weighted_deg':hue,
        'near_black_fraction':sum(v<.025 for v in y)/len(y),'near_white_fraction':sum(v>.98 for v in y)/len(y),
        'any_channel_clipping_fraction':clipped/len(y)}

def compare_regions(a,b,annotations):
    require(set(annotations)==REQUIRED_ROIS,'All six fixed subject ROIs needed')
    results={}
    with Image.open(a['file']) as first, Image.open(b['file']) as second:
        require(digest(a['file'])==a['sha256'] and digest(b['file'])==b['sha256'],'Actual immutable image pins differ')
        require(first.format==second.format=='PNG' and first.size==second.size,'Matched PNG size/type required')
        w,h=first.size
        first=first.convert('RGB');second=second.convert('RGB')
        for role,poly in annotations.items():
            require(len(poly)>=3 and all(0<=x<w and 0<=y<h for x,y in poly),'In-frame polygon required')
            mask=Image.new('1',(w,h));ImageDraw.Draw(mask).polygon([tuple(p) for p in poly],fill=1)
            selection=list(mask.getdata());before=[p for p,m in zip(first.getdata(),selection) if m];after=[p for p,m in zip(second.getdata(),selection) if m]
            results[role]={'before':measure_pixels(before),'after':measure_pixels(after)}
    return {'status':'ENCODED_SDR_REGION_MEASUREMENT_ONLY','visual_review_required':True,'regions':results}
