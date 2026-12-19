"""Read the RockB and CuestaA captures at 0080b3d3. Estimate mineral
coverage from their actual 4 m surveys. Exclude fitted banks, photos and
occluder inference. No relighting, replacement image or UE performance claim.
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image

from MassifScale import Bake, WORLD, Y, field, gain, ground, intersect, load, mask
from MassifScale import pyramid, sample, shoot, u, unit, weight

STEPS = ((1033,35.95104,9.55355),(1054,39.71354,8.93587),(1075,43.47604,8.77811))
CUTS = ((500,188,582,301),(319,525,375,601),(265,427,338,481),(702,216,754,265))


def photos(root,name,digest,material="Mulch"):
    run = "118-WildwoodWalk"+name
    log = (root/"Evidence"/(run+".log")).read_text(errors="replace")
    assert "WILDWOOD_COVER sampled=127987 points=127987 material=MI_"+material+" " in log
    assert "VERDANT_SURFACES rock=MI_Gneiss soil=MI_"+material in log
    assert "WILDWOOD_FOREST digest="+digest in log
    assert log.index("WILDWOOD_LITTER bound=1")<log.index('Tracing Screenshot "ScreenShot00009"')
    assert "REGION_EYE digest="+digest+" detached=1 xyz=16400.00,-9700.00,11800.00 direction=-33.967,141.512 fov=83.000" in log
    frames = {}
    for shot in (9,10,11,32,33):
        stem = f"ScreenShot{shot:05d}"
        index = log.index('Tracing Screenshot "'+stem+'"')
        if shot<=11:
            frame,x,z = STEPS[shot-9]
            start = log.index(f'"CsvExecCommand : Shot" [Frame {frame}]')
            position = f"at location X={100*x:.3f} Y=0.000 Z={100*z:.3f}"
            assert position in log[start:index]
        else:
            assert log[:index].rsplit('REGION_SITE ',1)[1].startswith('name=Divide digest='+digest)
        with Image.open(root/"Tests"/("BookRoute-"+run)/"Saved/Screenshots/WindowsEditor"/(stem+".png")) as photo:
            assert photo.size==(1280,720)
            frames[shot] = np.array(photo,dtype=np.uint8)[:,:,:3]
    return frames


def lip(grid,swale,photo,step):
    frame,x,z = step
    box = (842,240,1202,360)
    p,n,jac,depth = shoot(grid,np.array([x+.14,0.,z+.64]),box,1)
    cover,slope,rock = mask(grid,p,n,jac,swale)
    width = np.linalg.svd(jac,compute_uv=False)[:,1]
    impact = cover*gain(cover,slope,rock,width)
    data = np.column_stack((cover,impact)).reshape(120,360,-1)
    d = depth.reshape(120,360)
    r = np.argmax(-np.diff(d,axis=0),axis=0)
    ix = np.arange(len(r))
    jump = d[r,ix]-d[r+1,ix]
    keep = (r>6)&(r<112)&(jump>.5)
    print(frame,"jumping columns",keep.sum())
    if keep.any():
        center = 1000-box[0]
        print("median m",round(float(np.median(jump[keep])),3),"x1000 y, step m",
              r[center]+box[1],round(float(jump[center]),3))
        for offset in (-5,5):
            rows = r[keep]+offset
            rgb = photo[rows+box[1],ix[keep]+box[0]]
            print(offset,"median RGB, rock, Massif",np.median(rgb,axis=0),
                  np.round(np.median(data[rows,ix[keep]],axis=0),3))
    return int(keep.sum())


def corners(p,grid):
    xy = p[:,:2]/4+128.
    i,j = xy.astype(int).T
    x,y = (xy-xy.astype(int)).T
    f = (x+y>1.).astype(int)
    bary = np.column_stack((abs(1.-x-y),np.minimum(x,1.-y),np.minimum(y,1.-x)))
    values = np.column_stack((grid[j+f,i+f,5],grid[j,i+1,5],grid[j+1,i,5]))
    assert np.max(abs((values*bary).sum(1)-field(p,grid)[:,5]))<1.e-8
    return bary,values


def recovery(values,bary,slope,bank=0.,dry=1.,litter=0.,enabled=1.):
    fine = ((1.-u(.14,.48,values))*bary).sum(1)
    coarse = (u(.52,.86,values)*bary).sum(1)
    deposit = (values*bary).sum(1)
    base = np.maximum(.61*(1.-u(.14,.48,deposit)),u(.52,.86,deposit))
    loss = .61*fine+coarse-base
    mix = .91*enabled*u(.02,.13,np.minimum(fine,coarse))*u(.05,.65,loss)
    mix *= dry*(1.-u(0.,.01,bank))*(1.-u(.08,.24,slope))*(1.-litter)
    return mix,base


def check():
    triangles = np.array([[.01,.97,.98],[.45,.5,.53],[.01,.24,.43],[.55,.91,.69]])
    same = np.broadcast_to([.5,.25,.25],triangles.shape)
    mix,_ = recovery(triangles,same,0.)
    assert mix[0]>.90 and np.all(mix[1:]==0.)
    for opts in (dict(bank=.01),dict(litter=1.),dict(dry=0.),dict(enabled=0.)):
        assert not recovery(triangles,same,0.,**opts)[0].any()
    # The canopy tap disappears at .24. Its fallback must have zero influence there.
    for grade in (.24,.25,.30):
        assert not recovery(triangles,same,grade)[0].any()
    assert 0.<recovery(triangles,same,.2399)[0][0]<2e-6
    rng = np.random.default_rng(18)
    vals = rng.uniform(0.,1.,(8192,3))
    f = rng.uniform(0.,1.,8192)
    w = np.column_stack((f,1.-f,np.zeros(len(f))))
    edge = recovery(vals,w,.04)[0]
    vals[:,2] = 1.-vals[:,2]
    assert np.array_equal(edge,recovery(vals,w,.04)[0])
    assert not recovery(vals,np.broadcast_to([1.,0.,0.],vals.shape),.04)[0].any()


def divide_rays(grid,x,y):
    eye = np.array([164.,-97.,118.])
    f = unit(np.array([42.,0.,13.])-eye)
    right = unit(np.array([-f[1],f[0],0.]))*np.tan(np.deg2rad(41.5))/640.
    down = np.cross(right,f)
    d = f+((x[:,None]-639.5)*right+(y[:,None]-359.5)*down)
    return intersect(grid,eye,d,(right,down))


def divide(grid,swale,frames,box):
    l,t,r,b = box
    y,x = np.mgrid[t:b,l:r].reshape(2,-1)
    p,n,jac,_ = divide_rays(grid,x,y)
    site = field(p,grid)
    assert site[:,1].min()>26. and site[:,0].min()>7.
    cover,slope,_ = mask(grid,p,n,jac,swale)
    w,values = corners(p,grid)
    factor,loose = recovery(values,w,slope)
    uv = p[:,:2]+p[:,2:]*[.14,-.19]
    dx,dy = (jac[:,:,:2]+jac[:,:,2:]*[.14,-.19]).transpose(1,0,2)
    foot = np.maximum(np.linalg.norm(dx,axis=1),np.linalg.norm(dy,axis=1))
    a,c,h,*_ = ground(p,foot)[1]
    fade = weight(dx,dy,p[:,2])
    c = (1.-fade)*c+fade*sample(swale,uv,dx,dy)[0][:,1]
    apron = u(.085,.82,loose*(1.-u(.27,.51,slope))*(1.+.61*a-.38*c+.26*h*(1.-fade)))
    # Upper bound only. Unknown actual accepted litter and root mat can
    # reduce the contribution further. All controls keep the original mask.
    effect = factor*u(.017,.063,site[:,8])*(1.-cover)*(1.-apron)
    assert effect.max()<=.91 and effect.min()>=0.
    rgb = np.array([frames[s][y,x] for s in (32,33)],float)
    assert np.median(abs(rgb[0]-rgb[1]))<1.
    red,green = rgb[:,:,0],rgb[:,:,1]
    rg = ((red-green)/np.maximum(1.,red+green)).mean(0)
    keep = (rgb[0]@Y>70)&(rgb[0]@Y<203)&(red[0]-green[0]>-9)
    lo,hi = np.percentile(rg[keep],[20,80])
    groups = (keep&(rg<lo),keep&(rg>hi))
    print("crop",l,"greener and redder fifth mean possible correction",
          np.round([effect[k].mean() for k in groups],3))
    if l==319:
        d = site[:,5]
        damp = u(.19,.74,site[:,4]+.12*(1.-u(.14,.48,d))-.08*u(.52,.86,d))
        for k in (530,546,562):
            j, = np.flatnonzero((x==348)&(y==k))
            print(k,"R-G, deposit, apron, damp, bound",
                  np.round([red[0,j]-green[0,j],d[j],apron[j],damp[j],effect[j]],3))
            if k==546:
                print("island, values, weights",p[j].round(3),values[j].round(3),w[j].round(3))
                assert effect[j]>.90 and apron[j]<.01


def main(root):
    check()
    swale = [x-.5 for x in pyramid(Bake.DEST/"Swale/T_Swale_Field.tga",512)]
    for name,(digest,_,file,key),expected in zip(("RockB","CuestaA"),WORLD[1:],((0,0,0),(249,316,360))):
        print(name,digest)
        grid = load(file,key,(257,257,12),"<f4").astype(float)
        frames = photos(root,name,digest)
        assert tuple(lip(grid,swale,frames[9+i],step) for i,step in enumerate(STEPS))==expected
        for box in CUTS:
            divide(grid,swale,frames,box)


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root",type=Path,help="Managed root containing Evidence and Tests")
    main(parser.parse_args().root)
