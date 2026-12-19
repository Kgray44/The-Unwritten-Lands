"""Replay the near floor, using held Roam and Corries ground targets.

Isolate the atlas at full near weight. No weather, grading, compression,
screen sampling, occlusion, GPU scheduling or claim of actual display.
"""
from hashlib import sha256

import numpy as np

import LitterScale
from CatchmentScale import Bake, DIGEST, field, u


CASES = (
    ("Drumlins","WoodlandCore/CrownBDrum.bin","Drumlins204/Survey.bin",
     "241f046a10d39d68aa0bc8bbf83db16c7a6299d7b46fdb166df93475b6765792",DIGEST,
     [(-268,-180),(-192,140),(-184,152),(-148,-308)]),
    ("Corries","Canopy232/CoverA.bin","Canopy232/CorriesA.bin",
     "ae203dbcabefc5c148b672deb7440a29130812f88363247662f8c5cd6cc52b73",
     "1364f2f06b0156c96ba5237ac663b621b77797982a4ef9b2986d9eb0f6047589",
     [(-64,352),(172,224),(156,36),(-88,-308)]),
)


def load(name,digest,shape,dtype):
    raw = (Bake.DEST/name).read_bytes()
    assert sha256(raw).hexdigest()==digest
    return np.frombuffer(raw,dtype).reshape(shape)


def compare(a,g,p,maps):
    site = field(p,g)
    d,m = site[:,5],site[:,4]
    damp = u(.19,.74,m+.12*(1.-u(.14,.48,d))-.08*u(.52,.86,d))
    h = np.column_stack((site[:,9:11],damp,np.ones(len(p))))
    old = h.copy()
    old[:,3] = 0.
    before = LitterScale.replay(a,*maps,p,old)
    after = LitterScale.replay(a,*maps,p,h)
    # New page choice applies to residual hay only. Changes to its height
    # can affect neighbours' weights, never create a new tree contribution.
    assert np.array_equal(before[1][:,1:3]>0.,after[1][:,1:3]>0.)
    assert np.max(abs(after[1].sum(axis=1)-1.))<1.e-8
    assert np.min(after[0][:,6])>.37 and np.min(after[0][:,7])>.44
    return before,after


def study(maps,case):
    name,cover,grid,cd,gd,points = case
    a = load(cover,cd,(513,513,4),np.uint8)
    g = load(grid,gd,(257,257,12),"<f4").astype(float)
    y,x = np.mgrid[0:90,0:90]
    delta = np.column_stack((x.ravel(),y.ravel()))*(2.4/89)-1.2
    for i,t in enumerate(points):
        p = t+delta
        canopy = LitterScale.bilinear(a,p*.5+256.)
        (old,mass,r),(new,layers,b) = compare(a,g,p,maps)
        print(name,t,"canopy N/L/M/D",canopy.mean(0),"Hay/Spruce/Hardwood/Humus",
              mass.mean(0),"to",layers.mean(0),"linear RGB",old[:,:3].mean(0),new[:,:3].mean(0))
        if i==0:
            assert mass[:,0].mean()>.40 and layers[:,0].max()==0.
            assert new[:,0].mean()<.84*old[:,0].mean()
        if i==1:
            assert np.array_equal(old,new) and np.array_equal(r,b)
        if i>1:
            assert layers[:,i-1].mean()>.69

    # A dry, low-grade subset of the canonical grid, by site rather than pixels.
    j,i = np.nonzero((g[:,:,0]>4.1)&(g[:,:,1]>26.)&(g[:,:,6]>.85)&
                     (g[:,:,3]<.35)&(g[:,:,8]>.05))
    p = np.column_stack((4.*i-512.,4.*j-512.))
    (old,_,r),(new,_,b) = compare(a,g,p,maps)
    extra = b-r
    print(name,len(i),"dry nodes, additional reads mean/max",extra.mean(),extra.max(),
          "zero extra",np.mean(extra==0))
    assert set(np.unique(extra))<={0.,2.,4.,6.} and extra.mean()<.68
    assert np.mean(extra==0)>.87
    assert np.isfinite(old).all() and np.isfinite(new).all()
    # Approach both branch endpoints from inside the zone. Compare the
    # material channels at the same position to exclude real soil grain.
    sample = p[:2048]
    for v in (0.,1.):
        h = np.broadcast_to([.95,0.,.3,v],(len(sample),4)).copy()
        first = LitterScale.replay(a,*maps,sample,h)[0]
        h[:,3] += (.5-v)*.0000002
        second = LitterScale.replay(a,*maps,sample,h)[0]
        assert np.max(abs(second-first))<.00001


if __name__=="__main__":
    np.set_printoptions(precision=3,suppress=True)
    textures = LitterScale.maps(Bake.DEST/"Litter")
    for entry in CASES:
        study(textures,entry)
