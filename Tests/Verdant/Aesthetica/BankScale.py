"""Replay fitted masks and register their dry boundary in actual player views.

Accepts binary stdout from BankSurvey built with db5178aa and /fp:precise.
Use --evidence to register the holds. Motion, player occlusion, TSR, native
texture filtering, actual lighting and visibility of a new material require UE.
"""
import argparse
from hashlib import sha256
from pathlib import Path

import numpy as np
from PIL import Image
from CatchmentScale import Bake, ground, u
from DriftScale import weight

DIGEST = "03725f0392e6d11416729ef56116e34747b14813ccb13001590735b2129820b4"

# REGION_SITE eye and target in metres. All held at 83 degrees horizontal.
BOIL=((16.8173,-46.7088,11.4939),(14.0466,-46.5007,10.1739))
STILL=((51.0894,-57.0309,8.1136),(52.2565,-58.5402,6.4036))
RIFF=((-17.0414,-40.1645,14.4154),(-15.6173,-41.4341,13.0954))
BANK=((59.0973,-55.7398,7.1086),(61.0832,-58.6955,5.5486))
POOL=((-20.7236,-40.4844,14.92),(-18.5315,-41.4034,13.36))


def at(p,g):
    xy=np.clip((p[:,:2]+[32.,76.])*4.,0,[463.999999,207.999999])
    i,j=xy.astype(int).T
    x,y=(xy-xy.astype(int)).T
    f=(x+y>1).astype(int)
    return (g[j+f,i+f]*np.abs(1-x-y)[:,None]+g[j,i+1]*np.minimum(x,1-y)[:,None]+g[j+1,i]*np.minimum(y,1-x)[:,None])


def trace(site,x,y,grid):
    eye,t=map(np.asarray,site)
    f=t-eye
    f/=np.linalg.norm(f)
    r=np.array([-f[1],f[0],0.])
    r/=np.linalg.norm(r)
    up=np.cross(f,r)
    d=f+((x[:,None]-639.5)*r+(359.5-y[:,None])*up)*(np.tan(np.deg2rad(41.5))/640.)
    lo=np.zeros(len(x))
    hi=np.full(len(x),14.)
    for _ in range(22):
        s=(lo+hi)*.5
        p=eye+d*s[:,None]
        under=at(p,grid[:,:,:1])[:,0]>p[:,2]
        hi,lo=np.where(under,s,hi),np.where(under,lo,s)
    vals=at(p,grid)
    assert abs(vals[:,0]-p[:,2]).max()<.00001
    return p,vals

def masks(p,v,sz):
    _,signals=ground(p,sz)
    _,y,z,w,tilt,_=signals
    b,t=v[:,1:3].T
    gravel=u(.01,.97,b+b*(1.-b)*(.97*y+1.44*z+.71*w))
    soak=u(.01,.98,t)
    r=np.maximum(b,t)
    h=r+r*np.maximum(0.,.615-r)*np.clip(.68*z+.34*y+.45*tilt,-.65,.65)
    margin=(1.-u(.018,.615,h))*(1.-u(.16,.70,gravel))*(1.-u(0.,.15,soak))
    old=1.-u(0.,.0025,r)
    new=Bake.mix(old,margin,u(1.18,1.62,p[:,2]))
    return old,new,soak,gravel


def shore_test(grid):
    j,i=np.mgrid[1:208,1:464]
    xy=np.column_stack((i.ravel(),j.ravel()))*.25-[32.,76.]
    src=grid[j,i].reshape(-1,4)
    use=(src[:,1]>0.)&(src[:,1]<1.)
    t=np.linspace(-.24,.24,9)
    coords=(xy[use,:,None]+np.stack(np.meshgrid(t,t)).reshape(2,-1)).transpose(0,2,1).reshape(-1,2)
    v=at(coords,grid)
    b,w,d=v[:,1:].T
    z=v[:,0]
    p=np.column_stack((coords,z))
    old,new,soak,gravel=masks(p,v,np.full(len(z),.007))
    unchanged=(b>=.615)|(soak>=.15)|(gravel>=.70)|(z<=1.18)|(d>=0.)
    assert np.array_equal(new[unchanged],old[unchanged])
    assert len(v)==280017 and len(v[d>0.])==16158
    assert np.min(b[d>0.])>.615 and np.max(d[new>.001])<-.03
    assert np.max(soak*gravel*new)<.007
    print("interpolated tests",len(z),"changed > .001",np.sum(abs(old-new)>.001),
          "wet support",np.sum(soak>=.15),"submerged",np.sum(d>0.))


def crossing(box,site,name,grid):
    l,t,r,b=box
    y,x=np.mgrid[t:b:6,l:r]
    p,v=trace(site,x.ravel(),y.ravel(),grid)
    a=p[:,:2]+p[:,2:]*[.14,-.19]
    dy,dx=np.gradient(a.reshape(*x.shape,2),axis=(0,1))
    sz=np.maximum(np.linalg.norm(dy,axis=2)/6.,np.linalg.norm(dx,axis=2)).ravel()
    # Use projected area just as in the material. A grazing footprint alone
    # can exceed 45 mm in the long direction with the near layer still active.
    drift=weight(dx.reshape(-1,2),dy.reshape(-1,2)/6.,p[:,2])
    assert not np.any((v[:,1]<.615)&(drift>0.))
    old,new,soak,gravel=masks(p,v,sz)
    assert np.array_equal(old[v[:,3]>0.],new[v[:,3]>0.])
    old=old.reshape(x.shape)
    new=new.reshape(x.shape)
    result=[]
    for m in (old,new):
        steps=abs(np.diff(m,axis=1)).max(axis=1)
        use=steps>0
        if not use.any():
            result.append((0.,0.))
            continue
        span=((m>.1)&(m<.9)).sum(axis=1)[use]
        result.append((np.median(steps[use]),np.median(span)))
    print(name,"row median of largest step, total transition pixels",np.round(result,4))
    if result[0][0]:
        assert result[1][0]<.10 and result[1][0]<.15*result[0][0]
    return old,x,y


def register(old,x,y,path):
    img=np.asarray(Image.open(path),float)
    assert img.shape[:2]==(720,1280)
    row,col=np.nonzero(np.diff(old>.5,axis=1))
    xx,yy=x[row,col],y[row,col]
    active=(xx>16)&(xx<1263)
    xx,yy=xx[active],yy[active]
    measures=[]
    for shift in (-12,0,12):
        j=xx[:,None]+shift+np.arange(-2,3)
        d=np.linalg.norm(img[yy[:,None],j+2,:3]-img[yy[:,None],j,:3],axis=2)
        measures.append(np.median(d.max(axis=1)))
    print(path.name,"projected edges",len(xx),"median RGB step at -12, 0, +12 px",np.round(measures,2))


def main(source,evidence,followup):
    assert sha256(source.read_bytes()).hexdigest()==DIGEST
    grid=np.fromfile(source,"<f4").reshape(209,465,4).astype(float)
    shore_test(grid)
    views=[(BOIL,(0,50,1280,566),"Boil",23),(RIFF,(0,155,1280,560),"Riffle",21),
           (POOL,(680,115,1220,677),"Pool",29),(STILL,(0,160,1280,575),"Stillwater",0),
           (BANK,(0,295,1280,645),"Bank",0)]
    for eye,box,name,n in views:
        old,x,y=crossing(box,eye,name,grid)
        if n and evidence:
            runs=(("RoamA","RoamC") if n==29 else ("RiverB",))
            if followup:
                runs=(("RoamD","RoamE") if n==29 else ("RiverB","RiverC"))
            for tag in runs:
                folder=evidence/("BookRoute-118-WildwoodWalk"+tag)/"Saved/Screenshots/WindowsEditor"
                if followup:
                    log=(evidence.parent/"Evidence"/("118-WildwoodWalk"+tag+".log")).read_text(errors="replace")
                    kind={"RoamD":"Litter","RoamE":"Drift"}.get(tag,"Catchment")
                    assert "rock=MI_Gneiss soil=MI_"+kind in log
                    pose=("REGION_SITE name="+name+" digest=845b1ddb xyz="+
                          ",".join(f"{v*100:.2f}" for v in eye[0])+" target="+
                          ",".join(f"{v*100:.2f}" for v in eye[1]))
                    assert pose in log
                    if kind!="Catchment":
                        assert log.index("WILDWOOD_LITTER bound=1")<log.index(pose)
                    print(tag,kind)
                else:
                    print(tag)
                for i in (n,n+1):
                    register(old,x,y,folder/("ScreenShot%05d.png"%i))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    parser.add_argument("--evidence",type=Path)
    parser.add_argument("--followup",action="store_true",help="Compare RoamD/E and RiverB/C controls")
    main(**vars(parser.parse_args()))
