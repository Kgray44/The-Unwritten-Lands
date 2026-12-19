"""Screen-space test for the Divide view on 845b1ddb.

Use optional --evidence with the Tests root containing both BookRoute walks.
A registration check, not a rendering or a reconstruction of the carved bed.
The treatment test measures the unlit field before weather and vegetation.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path

import numpy as np
from PIL import Image

from CatchmentScale import Bake, DIGEST, field, ground, read, soil, u
from Tools.Verdant.Aesthetica import Drift

BOXES = [(260,542,495,694),(431,600,745,711),(848,419,956,591),(442,482,535,578)]
A = np.array([[.96,.28],[-.28,.96]])
B = np.array([[5.,-12.],[12.,5.]])/13.


def pose(roi,g):
    l,t,r,b=roi
    y,x=np.mgrid[t:b,l:r].reshape(2,-1)
    eye=np.array([164.,-97.,118.])
    f=np.array([42.,0.,13.])-eye
    f=f/np.linalg.norm(f)
    right=np.array([-f[1],f[0],0.])
    right/=np.linalg.norm(right)
    up=np.cross(f,right)
    dn=np.tan(np.deg2rad(83./2.))/640.
    d=f+((x[:,None]-639.5)*right+(359.5-y[:,None])*up)*dn
    lo=np.zeros(len(x))
    hi=np.full(len(x),295.)
    for _ in range(20):
        s=(lo+hi)*.5
        p=eye+d*s[:,None]
        under=field(p,g[:,:,:1])[:,0]>p[:,2]
        hi,lo=np.where(under,s,hi),np.where(under,lo,s)
    err=abs(field(p,g[:,:,:1])[:,0]-p[:,2])
    assert np.max(err)<.001
    xy=p[:,:2]+p[:,2:]*[.14,-.19]
    Y,X=np.gradient(xy.reshape(b-t,r-l,2),axis=(0,1))
    sz=np.maximum(np.linalg.norm(X,axis=2),np.linalg.norm(Y,axis=2)).ravel()
    return p,xy,sz,X.reshape(-1,2),Y.reshape(-1,2)


def lattice(xy,k):
    a=np.array([[.8,.6],[-.6,.8]])
    for i in range(k):
        a=np.array([[.28,.96],[-.96,.28]])@a
    q=xy@a.T*(.214*4.57**k)
    A=q[:,0]-.57735027*q[:,1]
    B=1.15470054*q[:,1]
    return np.stack((A,B,A+B),axis=1)


def signal(file,box):
    l,t,r,b=box
    rgb = np.asarray(Image.open(file))[t:b,l:r,:3].astype(float)
    Y=rgb@[.2126,.7152,.0722]
    return Y


def residual(img,s):
    radius=int(s*3)
    weight=np.exp(-.5*(np.arange(-radius,radius+1)/s)**2)
    weight/=weight.sum()
    def blur(x):
        return np.convolve(np.pad(x,radius,'reflect'),weight,'valid')
    return img-np.apply_along_axis(blur,0,np.apply_along_axis(blur,1,img))


def cc(a,b):
    return np.corrcoef(a.ravel(),b.ravel())[0,1]


def pyramid():
    path = Bake.DEST/"Drift/T_Drift_Field.tga"
    manifest = json.loads(Path(Drift.__file__).with_suffix(".json").read_text())
    assert sha256(path.read_bytes()).hexdigest()==manifest["sha256"]
    pixels = np.fromfile(path,np.uint8,offset=18).reshape(512,512,4)[:,:,[2,1,0,3]]
    assert np.array_equal(pixels,Drift.maps())
    levels = [pixels/255.-.5]
    for power in reversed(range(9)):
        n = 2**power
        levels.append(levels[-1].reshape(n,2,n,2,4).mean((1,3)))
    # Check quantized finite differences including both wrap boundaries.
    h = levels[0][:,:,0]*.031+levels[0][:,:,1]*.017
    for axis,ch in ((1,2),(0,3)):
        raw = (np.roll(h,-1,axis)-np.roll(h,1,axis))/.6
        assert abs(raw-.1*levels[0][:,:,ch]).max()<.00053
    return levels


def weight(dx,dy,h,line=1.18):
    area = np.abs(dx[:,0]*dy[:,1]-dx[:,1]*dy[:,0])
    width = np.maximum(np.sqrt(area),.16*np.sqrt((dx*dx+dy*dy).sum(axis=1)))
    return u(.045,.121,width)*u(line,line+.44,np.asarray(h))


def sample(levels,xy,dx,dy,mip=0):
    def chart(frame,scale,offset):
        m = frame.T/scale
        return read(levels,xy@m+offset,dx@m,dy@m,mip)[0]
    s = chart(A,153.6,0.)
    t = chart(B,127.1,[.593,.351])
    v = (.72*s[:,:2]+.69*t[:,:2])*[1.08,.86]
    v[:,1] += .21*v[:,0]
    d = .10*(.72*s[:,2:]@A+(.69*153.6/127.1)*t[:,2:]@B)
    return v.clip(-.5,.5),d


def probe(levels):
    # Walking, isolated wash, rotation and the first distance transition.
    rng = np.random.default_rng(129)
    xy = rng.uniform(-512.,512.,(4096,2))
    a = np.array([1.,0.])
    b = np.array([0.,1.])
    assert weight(np.array([.044*a,.24*a,.6*a]),np.array([.044*b,.3*b,.8*b]),
                  [25.,1.18,3.],3.).max()==0.
    assert weight(np.array([.044*a,.19*a]),np.array([.044*b,.001*b]),[26.,26.]).max()==0.
    q = np.linspace(.044,.122,601)[:,None]
    coords = q*a
    widths = weight(coords,q*b,4.)
    for theta in np.linspace(0.,np.pi,181):
        c,s = np.cos(theta),np.sin(theta)
        test = weight(c*coords+s*q*b,c*q*b-s*coords,4.)
        assert abs(widths-test).max()<1.e-10
    assert widths[0]==0. and widths[-1]==1. and np.min(np.diff(widths))>=0.
    assert np.max(np.diff(widths))<.0026
    dx,dy = np.broadcast_to(a*.17,xy.shape),np.broadcast_to(b*.23,xy.shape)
    target,tilt = sample(levels,xy,dx,dy)
    print("RMS slope",np.sqrt(np.mean((tilt*tilt).sum(axis=1))))
    assert np.count_nonzero(abs(target)>=.5)<len(target)*.01
    for level in (1,3,6,9):
        val,slope = sample(levels,xy,dx,dy,level)
        print("minimum mip",level,"sigma",val.std(axis=0),"slope",slope.std())
        assert np.isfinite(val).all() and np.isfinite(slope).all()
    # Each individual texture repeats, but their composite must not line up.
    for frame,span in ((A,153.6),(B,127.1)):
        for axis in frame:
            other,_ = sample(levels,xy+axis*span,dx,dy)
            assert np.abs([cc(x,y) for x,y in zip(target.T,other.T)]).max()<.6


def lock(contrast,phase):
    # Demeaning also removes finite-window leakage from constant surfaces.
    x = np.abs(contrast.ravel())
    return np.abs((x-x.mean())@phase)/(len(x)*x.std())


def main(evidence):
    path = Bake.DEST/"Drumlins204/Survey.bin"
    assert sha256(path.read_bytes()).hexdigest()==DIGEST
    g = np.fromfile(path,'<f4').reshape(257,257,12).astype(float)
    np.set_printoptions(precision=4,suppress=True)
    levels = pyramid()
    probe(levels)
    for box in BOXES:
        p,xy,sz,dx,dy = pose(box,g)
        phase = np.exp(lattice(xy,1)*2j*np.pi)
        l,t,r,b = box
        signals = ground(p,sz)[1]
        feature = signals[1]
        alpha = weight(dx,dy,p[:,2])
        corrected = Bake.mix(feature,sample(levels,xy,dx,dy)[0][:,1],alpha)
        # The unlit root and forest potentials use all four octaves. Hold
        # the original large patches while the problematic metre band fades.
        fields = [signals[0],corrected]+[v*(1-alpha) for v in signals[2:]]
        site = field(p,g)
        error = abs(np.vstack(soil(site,fields)[:2])-np.vstack(soil(site,signals)[:2]))
        print("root and forest potential absolute shift mean/p95",error.mean(),np.percentile(error,95))
        assert error.mean()<.05 and np.percentile(error,95)<.13
        old,new = [residual(v.reshape(b-t,r-l),4) for v in (feature,corrected)]
        print(box,"mean weight",alpha.mean(),"unlit contrast sigma",old.std(),new.std(),
              "unlit octave 1 harmonic",lock(old,phase),lock(new,phase))
        assert lock(new,phase).max()<.025 and lock(old,phase).min()>.10
        assert .53<new.std()/old.std()<.85
        if evidence:
            for run in "AC":
                root = evidence/("BookRoute-118-WildwoodWalkRoam"+run)/"Saved/Screenshots/WindowsEditor"
                for i in (35,36):
                    img = signal(root/("ScreenShot%05d.png"%i),box)
                    c = residual(img,4).clip(-8,8)
                    print(run,i,"measured Y corr",round(cc(c,old),3),
                          "contrast harmonic",lock(c,phase))


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence",type=Path)
    main(**vars(parser.parse_args()))
