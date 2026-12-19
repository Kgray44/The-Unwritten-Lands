"""Screen evidence and separate dry projection estimates for the 114 Fracture walks.

Use the uncarved FaciesSurvey.cpp grids (Survey<seed>.bin). Poses are
estimated from corresponding recorded player positions with +15/+64 cm
eye offsets and a 90 degree horizontal field. No new renderer or capture.
"""
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

from FractureScale import field, rays, u, unit
from HumusScale import ground


# Half-open first-frame witnesses clear of conspicuous foreground objects.
# Windows book shots 14/15 and editor Uplands 11/12 share the W transect.
BOOK = {
    1166:("Cove","13780f7c",(889,291,942,315)),
    31:("Birch","d18624af",(1137,275,1181,298)),
    109:("Bluff","0aeba0a3",(1160,94,1196,135)),
}
STUDY = {
    205:("Uplands205A","1d843395",(1002,214,1065,253)),
    207:("Uplands207A","bf9257ba",(590,454,664,470)),
    222:("Uplands222A","88e632a1",(1156,218,1189,269)),
}


def check_grid(seed,digest,grid):
    # Recompute the native Valley::World identity from integral centimetres.
    def mix(x):
        x = ((x ^ (x>>16))*0x7feb352d)&0xffffffff
        x = ((x ^ (x>>15))*0x846ca68b)&0xffffffff
        return x ^ (x>>16)
    h = mix(seed^8)
    for cm in np.rint(100*grid[:,:,0]).astype(int).flat:
        h = mix(h ^ (int(cm)&0xffffffff))
    if h!=int(digest,16) or not np.isfinite(grid).all():
        raise ValueError("Wrong or invalid survey grid "+digest)


def eyes(log,digest,book):
    def one(pattern):
        values = re.findall(pattern,log)
        if len(values)!=1:
            raise ValueError("Missing or ambiguous control "+pattern)
        return values[0]
    producer = "54530103" if book else "54530104"
    ready = one("VALLEY_READY recipe=8 available=1 producer="+producer+" digest="+digest)
    count,sampled = one(r"VALLEY_MESH points=(\d+) faces=\d+ fields=1 sampled=(\d+)")
    stage = log.split("VALLEY_MESH points=")[-1].split(ready)[0]
    if count!=sampled or "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Fracture" not in stage:
        raise ValueError("Incomplete field or wrong material")
    log = log.split(ready)[1]
    one(r"ARBOR V02 READY control=0 total=\d+ digest="+digest+r" wind=6\.000,2\.000 wet=0\.000")
    frames = re.findall(r'\[\s*(\d+)\]LogCsvProfiler: Display: CSVEvent "CsvExecCommand : Shot"',log)
    def pose(frame):
        xyz = one(r"\[\s*"+frame+r"\]LogCharacterMovement: [^\n]+ FindFloor: [^\n]+"
                  r" at location X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)")
        return np.array(xyz,float)*.01
    a,b = map(pose,frames[-2:])
    if not np.allclose([a[0],b[0],a[1],b[1]],[43.47604,47.71753,0.,0.],rtol=0.,atol=.001):
        raise ValueError("Wrong route")
    return a+[.15,0.,.64],b+[.15,0.,.64]


def screen(folder,index):
    with Image.open(folder/f"ScreenShot{index:05d}.png") as image:
        if image.size!=(1280,720):
            raise ValueError("Unexpected resolution")
        return np.asarray(image)[:,:,:3].astype(float)


def review(root,grids,seed,label,digest,rect):
    book = seed in BOOK
    log = root/"Evidence"/f'114-{label}{"Smoke" if book else ""}.log'
    a,b = eyes(log.read_text(encoding="utf-8",errors="replace"),digest,book)
    grid = np.fromfile(grids/f"Survey{seed}.bin","<f4").reshape(257,257,8).astype(float)
    check_grid(seed,digest,grid)
    dy,dx = np.gradient(grid[:,:,0],4.)
    smooth = unit(np.stack((-dx,-dy,np.ones_like(dx)),axis=-1))
    p,n,jac,_ = rays(a,rect,grid,smooth)
    height,channel,_,rock,_,deposit,_,_ = field(p,grid).T
    if (channel<=26.).any() or np.max(np.abs(height-p[:,2]))>.001:
        raise ValueError("Unresolved or potentially carved patch")
    # Reproject the terrain witness. The second view can contain different
    # shadows, foliage, occlusion, exposure or TAA. No temporal score.
    x,y,z = (p-b).T
    i,j = np.rint([639.5+640*y/x,359.5-640*z/x]).astype(int)
    if min(x)<=0 or min(i)<0 or min(j)<0 or max(i)>=1280 or max(j)>=720:
        raise ValueError("Reprojection leaves the viewport")
    run = f"BookRoute-{label}114" if book else "114-"+label
    folder = root/"Tests"/run/"Saved/Screenshots"/("Windows" if book else "WindowsEditor")
    first = 14 if book else 11
    left,top,right,bottom = rect
    print(run,digest,"rect",rect,"estimated eyes",a,b)
    for shot in (first,first+1):
        image = screen(folder,shot)
        sample = image[top:bottom,left:right].reshape(-1,3) if shot==first else image[j,i]
        weights = [.2126,.7152,.0722]
        display = sample@weights
        sky = np.median(image[112:148,603:639]@weights)
        print("  shot",shot,"display Y median/sd, clipped %, sky median",
              np.round([np.median(display),display.std(),100*np.mean(sample.max(1)==255),sky],2))
    # Use the original dry masks in the exposed interval above the wash.
    # On the low, flat sand verify the slope exclusion for both rock paths.
    slope = 1.-n[:,2]
    dev = np.degrees(np.arccos(np.clip(n@unit(n.mean(0)),-1.,1.)))
    span = np.linalg.svd(jac,compute_uv=False)
    print("  Z range, median cm/px, p95 normal deviation",
          np.round([height.min(),height.max(),*np.median(span,0)*100,np.percentile(dev,95)],3))
    if height.max()<3. and slope.max()<.035:
        print("  below outcrop, bluff and toe slope thresholds",round(float(slope.max()),5))
        return
    if height.min()<=7.:
        raise ValueError("Outside dry rock model")
    foot = np.linalg.norm(jac[:,:,:2]+jac[:,:,2:]*[.14,-.19],axis=2).max(1)
    _,(x,y,z,*_) = ground(p,foot)
    loose = np.maximum(u(.52,.86,deposit),.61*(1.-u(.14,.48,deposit)))*(1.-u(.27,.51,slope))
    apron = u(.085,.82,loose*(1.+.61*x-.38*y+.26*z))
    weather = rock+.16*x+.09*y+.04*z
    outcrop = u(.20,.72,weather+.34*u(.10,.37,slope))*u(.035,.165,slope)*(1.-.84*apron)
    mask = np.maximum(outcrop,u(.17,.38,slope)*(1.-apron))
    width = span[:,1]
    print("  median mask, near grain, joint weight (no bank, unit mix)",
          np.round(np.median([mask,mask*(1.-u(.0075,.041,width)),mask*(1.-u(.135,.38,width))],1),4))


if __name__=="__main__":
    for key,args in {**BOOK,**STUDY}.items():
        review(Path(sys.argv[1]),Path(sys.argv[2]),key,*args)
