"""Compare registered Litter, Drift and Swale holds or forecast the slope.

Use --evidence with the Tests root. Derive only from captured RGB and the
registered ground, never from a generated gameplay image. The Swale probes
are source signals without TSAA, BC7 compression, lighting or streamed mips.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path

import numpy as np

from DriftScale import (A,B,BOXES,Bake,DIGEST,cc,field,ground,lattice,lock,pose,
                        pyramid,residual,sample,signal,soil,u,weight)
from HumusScale import AXES
from Tools.Verdant.Aesthetica import Drift,Swale,SwaleLayer


def influence(xy,foot):
    # Two coarsest terms of StreamDeposits. At Divide there is also a
    # small remaining contribution from octave 2. Exclude it here.
    axis=AXES.copy()
    grad=np.zeros_like(xy)
    for i,frequency in enumerate((.214,.214*4.57)):
        a,b=(xy@axis.T*frequency).T
        skew=np.column_stack((a-.57735027*b,1.15470054*b))
        cell=np.floor(skew)
        fx,fy=(skew-cell).T
        top=(fx+fy>=1.).astype(np.uint32)
        ex=np.stack((top,np.ones_like(top),np.zeros_like(top)),axis=1)
        ey=ex[:,[0,2,1]]
        x=fx[:,None]-ex+.5*(fy[:,None]-ey)
        y=.8660254*(fy[:,None]-ey)
        t=np.maximum(0.,.75-x*x-y*y)
        weight=t**3
        inv=1./weight.sum(axis=1,keepdims=True)
        cx,cy=cell.astype(np.int32).view(np.uint32).T
        bits=((cx[:,None]+ex)*0x8da6b343)^((cy[:,None]+ey)*0xd8163841)
        bits^=((i+1)*0x9e3779b9)&0xffffffff
        bits=(bits^(bits>>16))*0x7feb352d
        bits^=bits>>15
        h=(bits>>8)/16777216.-.5
        delta=-6.*inv*t*t*(h-(weight*h).sum(axis=1,keepdims=True)*inv)
        d=np.column_stack([(v*delta).sum(axis=1) for v in (x,y)])@axis
        grad+=d*(.11+.136*i)*(1.-u(.24,.84,foot*frequency))[:,None]
        axis=np.array([[.28,.96],[-.96,.28]])@axis
    return grad/np.sqrt(1.+4.5*(grad**2).sum(axis=1,keepdims=True))


def material():
    manifest=json.loads(Path(Swale.__file__).with_suffix(".json").read_text())
    for path in (Path(Swale.__file__),Path(Drift.__file__)):
        assert sha256(path.read_bytes().replace(b"\r",b"")).hexdigest()==manifest["sources"][path.name]
    data=(Bake.DEST/"Swale"/"T_Swale_Field.tga").read_bytes()
    assert sha256(data).hexdigest()==manifest["sha256"]
    assert manifest["slope_decode"]==Swale.DECODE==.8 and ".80*" in SwaleLayer.NEW
    rgba=np.frombuffer(data,np.uint8,offset=18).reshape(512,512,4)[:,:,[2,1,0,3]]
    assert np.array_equal(rgba,Swale.maps())
    levels=[rgba/255.-.5]
    assert np.array_equal(rgba[:,:,0],Drift.maps()[:,:,0])
    h=levels[0][:,:,:2]@manifest["height_m"]
    for axis,channel in ((1,2),(0,3)):
        slope=(np.roll(h,-1,axis)-np.roll(h,1,axis))/.6
        assert abs(slope-levels[0][:,:,channel]*Swale.DECODE).max()<.0034
    for k in reversed(range(9)):
        n=2**k
        levels.append(levels[-1].reshape(n,2,n,2,4).mean((1,3)))
    print("height range m",np.round([h.min(),h.max()],4))
    return levels


def profile(levels,xy,dx,dy):
    v,d=sample(levels,xy,dx,dy)
    return v[:,1],d*(Swale.DECODE/.10)


def distant(levels):
    rng=np.random.default_rng(18356)
    xy=rng.uniform(-512.,512.,(16000,2))
    previous=np.inf
    for size in (.09,.24,.38,.57,.95,1.42,2.8):
        dx=np.broadcast_to([size,0.],xy.shape)
        dy=dx[:,::-1]
        value,d=profile(levels,xy,dx,dy)
        assert np.mean(abs(value)>=.5)<.01
        assert d.std()<=previous+1.e-9
        previous=d.std()
        # Probe a 1/4 texel screen translation at each distance. Compare to
        # full shifts at the same scale to catch discontinuous wrap or LOD.
        a,b=[profile(levels,xy+k*dx,dx,dy)[1] for k in (.25,1.)]
        print("m/px",size,"tilt sigma, 1/4 and 1 pixel RMS delta",
              np.round([d.std(),np.sqrt(np.mean((d-a)**2)),np.sqrt(np.mean((d-b)**2))],4))
        assert np.mean((d-a)**2)<.24*np.mean((d-b)**2)
        if size==.24:
            for frame,cycle in ((A,153.6),(B,127.1)):
                for axis in frame:
                    other,delta=profile(levels,xy+axis*cycle,dx,dy)
                    assert abs(cc(value,other))<.60
                    assert max(abs(cc(x,y)) for x,y in zip(d.T,delta.T))<.60


def frame(root,run,kind,box,phase,source,tilt):
    name="118-WildwoodWalkRoam"+run
    log=(root.parent/"Evidence"/(name+".log")).read_text(errors="replace")
    assert "rock=MI_Gneiss soil=MI_"+kind in log
    check="REGION_SITE name=Divide digest=845b1ddb xyz=16400.00,-9700.00,11800.00 target=4200.00,0.00,1300.00"
    assert log.index("WILDWOOD_LITTER bound=1")<log.index(check)
    path=root/("BookRoute-"+name)/"Saved/Screenshots/WindowsEditor"
    measured=[]
    for i in (35,36):
        img=signal(path/("ScreenShot%05d.png"%i),box)
        c=residual(img,4).clip(-8,8)
        correlation=[cc(c,residual(a.reshape(img.shape),4)) for a in (source,*tilt.T)]
        measured.append([img.mean(),np.median(abs(c)),lock(c,phase).max(),*correlation])
        print(run,i,"mean Y, median abs high-pass, strongest harmonic, corr pigment/dx/dy",
              np.round(measured[-1],4))
    return np.asarray(measured)


def holds(root):
    """Reproduce the fixed-window photo evidence. No timing inference."""
    import BankScale as bank
    from Evidence import pairs
    from UnderstoryScale import load
    pairs(root.parent,swale=True)
    grid = load("Drumlins204/Survey.bin",DIGEST,(257,257,12),"<f4").astype(float)
    fitted = load("Rill204/BankA.bin",bank.DIGEST,(209,465,4),"<f4").astype(float)
    levels,stock = material(),pyramid()
    results = []
    for box in BOXES:
        print("Divide",box)
        p,xy,sz,dx,dy = pose(box,grid)
        phase = np.exp(lattice(xy,1)*2j*np.pi)
        a,d = sample(stock,xy,dx,dy)
        v,s = profile(levels,xy,dx,dy)
        results.append([frame(root,"D","Litter",box,phase,ground(p,sz)[1][1],influence(xy,sz)),
                        frame(root,"E","Drift",box,phase,a[:,1],d),
                        frame(root,"F","Swale",box,phase,v,s),
                        frame(root,"G","Swale",box,phase,v,s)])
    rows = np.asarray(results).transpose(1,0,2,3).reshape(4,-1,6)
    for tag,run in zip("DEFG",rows):
        ratio = run[:,1]/rows[0,:,1]
        print(tag,"relief relative to D, max mean Y delta from E, harmonic range",
              np.round([ratio.min(),ratio.max(),abs(run[:,0]-rows[1,:,0]).max(),
                        run[:,2].min(),run[:,2].max()],5))
    old,x,y = bank.crossing((680,115,1220,677),bank.POOL,"Pool",fitted)
    for tag in "DEFG":
        job = "118-WildwoodWalkRoam"+tag
        expected = "REGION_SITE name=Pool digest=845b1ddb xyz=-2072.36,-4048.44,1492.00 target=-1853.15,-4140.34,1336.00"
        log = (root.parent/"Evidence"/(job+".log")).read_text(errors="replace")
        assert log.index("WILDWOOD_LITTER bound=1")<log.index(expected)
        path = root/("BookRoute-"+job)/"Saved/Screenshots/WindowsEditor"
        print(tag,"Pool")
        for shot in (29,30):
            bank.register(old,x,y,path/f"ScreenShot{shot:05d}.png")


def main(root):
    grid=Bake.DEST/"Drumlins204/Survey.bin"
    assert sha256(grid.read_bytes()).hexdigest()==DIGEST
    g=np.fromfile(grid,"<f4").reshape(257,257,12).astype(float)
    levels=material()
    stock=pyramid()
    distant(levels)
    for box in BOXES:
        p,xy,sz,dx,dy=pose(box,g)
        l,t,r,b=box
        phase=np.exp(lattice(xy,1)*2j*np.pi)
        signals=ground(p,sz)[1]
        prior=influence(xy,sz)
        measured,d=sample(stock,xy,dx,dy)
        v,delta=profile(levels,xy,dx,dy)
        alpha=weight(dx,dy,p[:,2])
        cover=Bake.mix(signals[1],v,alpha)
        old,new=[residual(a.reshape(b-t,r-l),4) for a in (signals[1],cover)]
        inputs=[signals[0],cover]+[q*(1.-alpha) for q in signals[2:]]
        site=field(p,g)
        err=abs(np.vstack(soil(site,inputs)[:2])-np.vstack(soil(site,signals)[:2]))
        print(box,"tilt SD Litter, Drift, Swale, pigment RMS ratio, max harmonic, mask mean/p95",
              np.round([prior.std(),d.std(),delta.std(),new.std()/old.std(),lock(new,phase).max(),
                        err.mean(),np.percentile(err,95)],4))
        assert .69<delta.std()/prior.std()<.88 and .70<new.std()/old.std()<1.
        assert lock(new,phase).max()<.035 and err.mean()<.05 and np.percentile(err,95)<.14
        if root:
            frame(root,"D","Litter",box,phase,signals[1],prior)
            frame(root,"E","Drift",box,phase,measured[:,1],d)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument("--evidence",type=Path)
    mode.add_argument("--holds",type=Path,help="Tests directory with RoamD through G")
    args=parser.parse_args()
    if args.holds:
        holds(args.holds)
    else:
        main(args.evidence)
