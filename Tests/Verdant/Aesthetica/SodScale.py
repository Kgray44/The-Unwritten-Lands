"""Projected soil under the three 117/118-WildwoodWalkA trail rectangles.

Use Drumlins 204 Survey.bin. Pawn positions are measured, eye offset
(+.15,0,+.64 metres), level forward and 90 degree horizontal FOV are
estimates. Uncarved terrain only. No competing vegetation, lighting,
temporal reconstruction, anisotropy or cooked BC7. Not a rendered test.
"""
from hashlib import sha256
import json
from pathlib import Path
import sys

import numpy as np
from CatchmentScale import DIGEST, field, ground, u
from FractureScale import pyramid, read
from Check import Bake, SodLayer
from Tools.Verdant.Aesthetica import Sod

VIEWS = {7:(17.13854,11.63556),11:(32.18854,10.15285),14:(43.47604,8.66845)}
CROPS = {7:((550,635,157,80),(604,525,49,41)),11:((581,658,102,37),(608,491,56,16)),
         14:((470,640,135,70),(562,562,115,40))}
D = np.array([[.64,.53],[-.49,.85]])
T = np.array([[.35,-.46],[.28,.19]])
CHARTS = (np.array([[.6,.8],[-.8,.6]])/6.4,np.array([[12.,-5.],[5.,12.]])/(13.*5.54))


def hit(eye,d,grid):
    lo,hi=np.zeros(len(d)),np.full(len(d),39.)
    for _ in range(20):
        t=(lo+hi)*.5
        p=eye+d*t[:,None]
        below=p[:,2]<=field(p,grid[:,:,:1])[:,0]
        lo,hi=np.where(below,lo,t),np.where(below,t,hi)
    assert np.abs(field(p,grid[:,:,:1])[:,0]-p[:,2]).max()<.001
    return p


def sample(grid,frame,rect):
    x,z=VIEWS[frame]
    eye=np.array([x+.15,0.,z+.64])
    l,t,w,h=rect
    y,x=np.mgrid[t:t+h,l:l+w].reshape(2,-1)
    d=np.column_stack((np.ones_like(x),(x-639.5)/640,(359.5-y)/640))
    p=hit(eye,d,grid)
    jac=np.stack([hit(eye,d+axis,grid)-p for axis in ([0.,1./640,0.],[0.,0.,-1./640])],axis=1)
    return p,jac


def warp(q):
    phase = q@D.T
    pos = q+np.sin(phase)@T
    jac = np.eye(2)+np.einsum("ik,ni,ij->nkj",T,np.cos(phase),D)
    return pos,jac


def forecast(p,jac,mips,minimum=0):
    dx,dy = jac[:,0,:2],jac[:,1,:2]
    xx,yy,xy = (np.sum(a*b,axis=1) for a,b in ((dx,dx),(dy,dy),(dx,dy)))
    area = np.abs(dx[:,0]*dy[:,1]-dx[:,1]*dy[:,0])
    major = np.sqrt(.5*(xx+yy+np.hypot(xx-yy,2.*xy)))
    minor = area/np.maximum(.000001,major)
    span = np.maximum(np.sqrt(area),.40*major)
    visible = (1.-u(.016,.0275,major))*(1.-u(.008,.017,minor))
    old = 1.-u(.005,.016,np.sqrt(np.maximum(xx,yy)))
    near = visible
    assert np.all(near[major>=.028]==0.)
    weight = 1.-u(.042,.123,span)
    foot = np.linalg.norm(jac[:,:,:2]+jac[:,:,2:]*[.14,-.19],axis=2).max(axis=1)
    x,y = ground(p,foot)[1][:2]
    uv,J = warp(p[:,:2])
    dr = np.einsum("nij,nkj->nki",J,jac[:,:,:2])
    values = []
    for m,off in zip(CHARTS,([0.,0.],[.37,.58])):
        value,mip = read(mips,uv@m.T+off,dr[:,0]@m.T,dr[:,1]@m.T,minimum)
        t = value[:,:2]*2.-1.
        slope = (t@m)/np.sqrt(np.maximum(.25,1.-(t*t).sum(axis=1,keepdims=True)))
        values.append(np.column_stack((slope,value[:,2:]-.5)))
    a,b = values
    blend = u(.12,.88,.5+.72*x-.56*y+.82*(b[:,3]-a[:,3]))
    v = a+(b-a)*blend[:,None]
    n = np.einsum("nkj,nk->nj",J,6.4*v[:,:2])
    strength = weight*(1.-.48*near)
    lump = np.clip(2.04*v[:,2]+.30*v[:,3],-.47,.53)
    return old,near,major,minor,weight,1.+strength*lump,n*strength[:,None],mip


def inspect(grid,mips):
    # Rotate the screen basis while leaving all world footprints unchanged.
    a = np.deg2rad(np.arange(361))
    s,c = np.sin(a),np.cos(a)
    axes = np.stack((c,-s,s,c),axis=1).reshape(-1,2,2)
    for long,short in ((.020,.004),(.015,.012),(.028,.003),(.085,.029),(.0,.0)):
        jac = np.zeros((len(a),2,3))
        jac[:,:,:2] = axes*[long,short]
        p = np.repeat([[13.,.22,9.]],len(a),axis=0)
        _,near,major,minor,w,*_ = forecast(p,jac,mips)
        assert np.max(abs(major-long))<1.e-9 and np.max(abs(minor-short))<1.e-9
        assert np.ptp(near)<1.e-10 and np.ptp(w)<1.e-10
        if long==.020:
            print("20 x 4 mm rotated near weight min/max",near.min(),near.max())
            assert near.min()>.71
    # Geometric Jacobian, including points beyond the route and both
    # sides of the origin. The warp must preserve area orientation.
    rng = np.random.default_rng(13771)
    q = rng.uniform(-474.,474.,(16000,2))
    uv,j = warp(q)
    error = max(np.max(abs((warp(q+step)[0]-uv)/.00001-j[:,:,k]))
                for k,step in enumerate(np.eye(2)*.00001))
    det = np.linalg.det(j)
    print("warp orientation",det.min(),det.max(),"max derivative error",error)
    assert det.min()>.65 and det.max()<1.39 and error<.000004
    p = np.column_stack((q,np.full(len(q),8.)))
    jac = np.zeros((len(p),2,3))
    jac[:,0,1],jac[:,1,0] = .011,.049
    # Measure the individual chart repeat directions as well as multiples.
    def measure(pos):
        value,n = forecast(pos,jac,mips)[5:7]
        return np.column_stack((value,n))
    initial = measure(p)
    repeats = []
    for chart in CHARTS:
        for axis in np.linalg.inv(chart).T:
            for m in (1.,2.):
                late = measure(p+np.array([*axis,0.])*m)
                repeats.append([np.corrcoef(a,b)[0,1] for a,b in zip(initial.T,late.T)])
    print("absolute lag maxima, value and normal XY",np.max(np.abs(repeats),axis=0))
    assert np.max(np.abs(repeats))<.22
    for frame,pairs in CROPS.items():
        for roi in pairs:
            p,jac = sample(grid,frame,roi)
            site = field(p,grid)
            assert np.all((site[:,1]>26.)&(site[:,6]>.965)&(site[:,8]>.063)&(site[:,5]==.5))
            old,near,major,minor,w,value,n,mip = forecast(p,jac,mips)
            weak = forecast(p,jac,mips,minimum=5)[5]
            print(frame,roi,"mean mm long/short, Litter near old/new, Sod weight, value mean/std,",
                  "slope RMS, avg mip B, coarse-only value std",
                  np.round([major.mean()*1.e3,minor.mean()*1.e3,old.mean(),near.mean(),w.mean(),
                            value.mean(),value.std(),np.sqrt(np.mean(n*n)),mip.mean(),weak.std()],4))
            if roi==pairs[0]:
                assert near.mean()>.44 and near.mean()>old.mean()+.35
            elif frame!=11:
                assert value.std()>.067 and w.mean()>.64
            assert .90<value.mean()<1.12
    # Stationary site under changing view derivatives. Detect any hard switch
    # in level, tint or chart weight as the player approaches along the trail.
    p = np.repeat([[31.1,.04,9.3]],2049,axis=0)
    jac = np.zeros((len(p),2,3))
    jac[:,1,0] = np.geomspace(.001,.42,len(p))
    jac[:,0,1] = jac[:,1,0]*.31
    old,new,_,_,w,value,n,_ = forecast(p,jac,mips)
    changes = np.abs(np.diff(np.column_stack((new,w,value,n)),axis=0)).max(axis=0)
    print("max step weights, value, tilt across 2048 derivative steps",changes)
    assert changes.max()<.018 and w[-1]==0. and value[-1]==1. and new[0]==old[0]==1.


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    source = Path(sys.argv[1]).read_bytes()
    assert sha256(source).hexdigest()==DIGEST
    grid = np.frombuffer(source,"<f4").reshape(257,257,12).astype(float)
    folder = Bake.DEST/"Sod"
    info = json.loads(Path(Sod.__file__).with_suffix(".json").read_text())
    for f in (Path(Sod.__file__),Path(Bake.__file__)):
        assert info["sources"][f.name]==sha256(f.read_bytes().replace(b"\r",b"")).hexdigest()
    assert info==json.loads((folder/"bake.json").read_text())
    raw = folder/Sod.NAME
    assert sha256(raw.read_bytes()).hexdigest()==info["sha256"]
    assert SodLayer.PARAMS=={"SodMix":1.,"SodRelief":1.}
    mips = pyramid(raw,1024)
    z = (mips[0][:,:,3]-.5)*96.
    slope = np.stack([(np.roll(z,-1,k)-np.roll(z,1,k))/(2.*Sod.MM) for k in (1,0)],axis=2)
    normals = -slope/np.sqrt(1.+(slope*slope).sum(axis=2,keepdims=True))
    assert np.sqrt(np.mean((normals-(2.*mips[0][:,:,:2]-1.))**2))<.016
    inspect(grid,mips)
