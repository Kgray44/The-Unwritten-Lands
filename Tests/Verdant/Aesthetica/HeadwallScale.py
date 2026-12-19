"""Check CorriesB Headwall surface inputs and screen pairs in the held PNGs.

Input is the terrain-only first-hit buffer from Headwall.cpp. No invented
coverage from occluded ground. Does not predict rendering, lighting, shader
branch divergence, color after the canopy, hardware derivatives or BC mips.
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image

from CatchmentScale import Y,duff,field,ground,read,sat,soil,u
from UnderstoryScale import CASES,load

LEFT,TOP,WIDTH,HEIGHT=454,222,453,199
HIT_HASH="4530e231d4030f3ee03b2788c1f07ca9e36cb06188523963363902ea418e6ba5"


def point(x,y):
    return (y-TOP)*WIDTH+(x-LEFT)


def gradient(p,n):
    # Differentials of the individual intersected planes. Never subtract
    # unrelated first hits across a depth discontinuity.
    pitch=np.deg2rad(20.55028)
    forward=np.array([0.,np.cos(pitch),np.sin(pitch)])
    right=np.array([-1.,0.,0.])
    up=np.cross(forward,right)
    v=p-[47.718,3.463,9.3286]
    depth=v@forward
    ray=v/depth[:,None]
    step=np.tan(np.deg2rad(41.5))/640.
    y,x=np.mgrid[TOP:TOP+HEIGHT,LEFT:LEFT+WIDTH]
    assert np.max(abs(ray@right/step+639.5-x.ravel()))<.001
    assert np.max(abs(359.5-ray@up/step-y.ravel()))<.001
    assert np.all((n*ray).sum(axis=1)<0.)
    def differential(axis):
        tangent=axis-ray*((n@axis)/(n*ray).sum(axis=1))[:,None]
        return tangent*(step*depth)[:,None]
    return differential(right),differential(-up)


def coverage(hits):
    # Parent site streams are interpolated once again at fine positions.
    # On each source triangle this is the same affine interpolation.
    grid=load(CASES[1][2],CASES[1][4],(257,257,12),"<f4").astype(float)
    p=hits[:,:3]
    site=field(p,grid)
    _,dist,_,rock,_,deposit,_,_,packed,woods,meadow,_=site.T
    slope=1.-hits[:,5]
    delta=hits[:,9]
    assert np.all((dist>26.)&(p[:,2]>7.))
    assert abs(delta-packed).max()<1./255.
    dx,dy=gradient(p,hits[:,6:9])
    def length(q):
        return np.linalg.norm(q[:,:2]+q[:,2:]*[.14,-.19],axis=1)
    foot=np.maximum(length(dx),length(dy))
    assert min(foot)>.016
    coord,signals=ground(p,foot)
    a,b,c,_,tx,ty=signals
    talus=u(.52,.86,deposit)
    fines=1.-u(.14,.48,deposit)
    loose=np.maximum(talus,.61*fines)*(1.-u(.27,.51,slope))
    apron=u(.085,.82,loose*(1.+.61*a-.38*b+.26*c))
    weather=rock+.16*a+.09*b+.04*c+.34*u(.10,.37,slope)
    cliff=u(.20,.72,weather)*u(.035,.165,slope)*(1.-.84*apron)
    face=np.maximum(cliff,u(.17,.38,slope)*(1.-apron))
    earth=u(.017,.063,delta)*(1.-face)*(1.-apron)
    # Evaluate just the vkEarth * vkMat weight before litter, light and
    # weather. 1.28 m Duff with trilinear isotropic approximation.
    chart=read(duff()[0],coord,ground(p+dx,foot)[0]-coord,ground(p+dy,foot)[0]-coord,0)[0]
    high=chart[:,3]-.5
    chip=sat(19.*(chart[:,2]-.53*chart[:,0])+1.56*high)
    reach=1.-u(.012,.066,foot)
    amount=.88*(1.-face)*(1.-apron)*reach
    roots,_,damp,*_=soil(site,signals)
    mat=sat(roots+amount*reach*(.27*ty-1.60*high-.78*chip))
    # Headwall.THIN, all sampled sites clear of bank and swash.
    thin=u(.072,.17,slope)*u(.045,.265,rock)
    dry=1.-u(.50,.85,damp)
    bare=(1.-u(.34,.72,np.maximum(woods,meadow)))*(1.-.28*damp)
    m=.78*thin*dry*bare*(1.-fines)*(1.-talus)
    grain=np.clip(.58*a-.46*b+.38*tx+.96*high*amount,-.56,.56)
    old=earth*mat
    new=old*(1.-sat(m+m*(1.-m)*grain))
    assert np.all((new>=0.)&(new<=old)&(old<=1.))
    exclude=(face==1.)|(damp>=.85)|(slope<=.072)|(talus>=1.)|(fines>=1.)|(np.maximum(woods,meadow)>=.72)
    assert np.array_equal(old[exclude],new[exclude])
    return face,earth,old,new


def rays(hits):
    p=hits[:,:3]
    face,earth,before,after=coverage(hits)
    mid=point(650,300)
    print("650/300 xyz, normal Z, geometric Z, face, coarse slot",
          p[mid],hits[mid,5],hits[mid,8],face[mid],int(hits[mid,10]))
    assert int(hits[mid,10])==632028 and face[mid]==1.
    # Select geometrically, independently of the captured output pixels.
    far=[]
    for y in range(311,344):
        row=np.arange(point(587,y),point(705,y))
        far.append(row[np.abs(np.diff(p[row,1])).argmax()])
    far=np.array(far)
    lip=far+1
    separation=p[far,1]-p[lip,1]
    print("33 rows, median separation along Y, median rock weight difference",
          np.median(separation),np.median(face[far]-face[lip]))
    print("mean foreground rock/earth, mat before/after",*[a[lip].mean() for a in (face,earth,before,after)])
    print("crop fraction changing >.1, mean change",np.mean(before-after>.1),np.mean(before-after))
    assert np.all(separation>1.) and np.median(separation)>3.
    assert np.all(face[far]==1.) and np.all(before[far]==after[far])
    assert .24<before[lip].mean()<.4 and .07<after[lip].mean()<.16
    assert np.mean(before-after>.1)<.12
    return far


def pairs(image,box):
    # Even origins for both axes. Differences inside and between 2x2
    # screen groups at rest. These are luma codes, not linear reflectance.
    l,t,r,b=box
    assert l%2==0 and t%2==0
    y=image[t:b,l:r,:3]@Y
    stats=[]
    for v in (y,y.T):
        score=abs(np.diff(v,axis=1))
        stats.extend([score[:,::2].mean(),score[:,1::2].mean()])
    return np.array(stats)


def edge_stats(rgb,far):
    # Ground-only strip selected in B16/17 before testing any new layer.
    # The lower part of the break intersects grass on the far side.
    row=far//WIDTH+TOP
    valid=row<330
    left=rgb[far[:,None]-np.arange(2,10)]
    right=rgb[far[:,None]+np.arange(3,19)]
    near=right@Y
    contrast=np.linalg.norm(left.mean(axis=1)-right[:,:8].mean(axis=1),axis=1)
    # Three-tap second difference removes the local mean and ramp.
    fine=near[:,1:-1]-.5*(near[:,:-2]+near[:,2:])
    chroma=right[:,:,:2]-right[:,:,2:3]
    return np.array([valid.sum(),np.median(contrast[valid]),np.median(abs(fine[valid])),
                     np.percentile(abs(fine[valid]),90),*np.mean(chroma[valid],axis=(0,1))])


def photos(root,far,trial=None):
    runs=[(suffix,"118-WildwoodWalkCorries"+suffix) for suffix in ("A","B")]
    if trial:
        if not all(c.isalnum() or c in "-_" for c in trial):
            raise ValueError("Use only the evidence job ID")
        runs.append(("trial",trial))
    for suffix,job in runs:
        data=(root.parent/"Evidence"/(job+".log")).read_text(errors="replace")
        view="REGION_SITE name=Headwall digest=996ef6ce xyz=4771.80,346.30,932.86 target=4771.80,5964.49,3039.04"
        if suffix=="trial":
            stone="rock=MI_Foliation soil=MI_Litter" in data
            soil="rock=MI_Gneiss soil=MI_Regolith" in data
            assert stone!=soil and "snapshot=4d10e6c1a5185484" in data
        else:
            assert "rock=MI_Gneiss soil=MI_Litter" in data
        assert "REGION_EYE digest=996ef6ce detached=1 xyz=4771.80,346.30,932.86 direction=20.550,90.000" in data
        assert data.index("WILDWOOD_LITTER bound=1")<data.index(view)
        assert ("layout=8d90676a shape=962f9de9" in data)==(suffix!="A")
        folder=root/("BookRoute-"+job)/"Saved/Screenshots/WindowsEditor"
        for i in (16,17):
            with Image.open(folder/f"ScreenShot{i:05d}.png") as shot:
                assert shot.size==(1280,720)
                rgb=np.asarray(shot)[:,:,:3].astype(float)
            boulder=pairs(rgb,(308,490,388,536))
            ground=pairs(rgb,(512,462,608,526))
            print(suffix,i,"X/Y inside vs between, boulder",boulder.round(2),"ground",ground.round(2))
            if suffix!="trial":
                assert boulder[1]>2.8*boulder[0] and boulder[3]>1.7*boulder[2]
                assert .90<ground[1]/ground[0]<1.10
            if suffix!="A":
                window=rgb[TOP:TOP+HEIGHT,LEFT:LEFT+WIDTH].reshape(-1,3)
                print("rows, mean-strip RGB distance, fine Y median/p90, R-B, G-B",
                      edge_stats(window,far).round(3))
                print("depth boundary RGB difference at 5 px",
                      np.median(np.linalg.norm(window[far-2]-window[far+3],axis=1)))


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("hits",type=Path)
    cli.add_argument("--evidence",type=Path,help="Tests root containing the BookRoute folders")
    cli.add_argument("--trial",help="Matched single-change job ID on the same relief and canopy")
    args=cli.parse_args()
    if args.trial and not args.evidence:
        cli.error("--trial needs --evidence")
    hits=load(args.hits.resolve(),HIT_HASH,(HEIGHT*WIDTH,11),"<f4").astype(float)
    edges=rays(hits)
    if args.evidence:
        photos(args.evidence,edges,args.trial)
