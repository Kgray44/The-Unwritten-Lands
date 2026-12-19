"""Check actual Crag frames against the three independent stone charts.

Terrain-only projections with a geometric Jacobian, no placed objects,
camera jitter, exposure, weather, residency or per-pixel lighting model.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path

import numpy as np
from PIL import Image

from CatchmentScale import Bake, Y, u
from DriftScale import residual
from FractureScale import evaluate, field, pyramid, read, unit
from UnderstoryScale import CASES,load
from Tools.Verdant.Aesthetica import Bedrock, Granofels

SHOTS = (
    ("RoamC",23,[15.2323,-256.434,37.30],[16.,-252.,36.46]),
    ("CorriesA",24,[-275.9927,-14.0757,83.32],[-272.,-12.,82.48]),
)


def terrain(g,eye,target,rect,step):
    eye=np.array(eye)
    f=unit(np.array(target)-eye)
    right=unit(np.array([-f[1],f[0],0.]))
    up=np.cross(f,right)
    l,t,r,b=rect
    y,x=np.mgrid[t:b:step,l:r:step].reshape(2,-1)
    dn=np.tan(np.deg2rad(41.5))/640.
    d=f+((x[:,None]-639.5)*right+(359.5-y[:,None])*up)*dn
    h=g[:,:,:1]
    lo=np.zeros(len(x))
    hi=np.full(len(x),12.)
    for k in range(23):
        mid=.5*(lo+hi)
        p=eye+d*mid[:,None]
        hit=p[:,2]<field(p,h)[:,0]
        hi,lo=np.where(hit,mid,hi),np.where(hit,lo,mid)
    assert abs(p[:,2]-field(p,h)[:,0]).max()<.0001
    assert field(p,g)[:,1].min()>26.
    dy,dx=np.gradient(h[:,:,0],4.)
    ns=unit(np.stack((-dx,-dy,np.ones_like(dx)),axis=-1))
    n=unit(field(p,ns))
    i,j=np.floor(p[:,:2]/4.+128.).astype(int).T
    k=((p[:,0]+p[:,1])/4+256.-i-j>1.).astype(int)
    a,b,c=h[j+k,i+k,0],h[j,i+1,0],h[j+1,i,0]
    face=unit(np.column_stack((np.where(k,c-a,a-b),np.where(k,b-a,a-c),np.full(len(p),4.))))
    jac=np.stack([dn*mid[:,None]*(axis-d*((face@axis)/(d*face).sum(axis=1))[:,None])
                  for axis in (right,-up)],axis=1)
    assert np.all((d*face).sum(axis=1)<-.01)
    return p,n,jac


def section(kind):
    variant="F1" if kind=="Gneiss" else kind
    file=Path(Granofels.__file__).with_name(variant+".json")
    receipt=json.loads(file.read_text())
    if variant=="Granofels":
        for path in (Path(Granofels.__file__),Path(Bake.__file__)):
            assert receipt["sources"][path.name]==sha256(path.read_bytes().replace(b"\r",b"")).hexdigest()
    assert receipt["size_px"]==1024 and receipt["width_mm"]==1280
    def load_map(channel):
        name=f"T_{kind}_{channel}.tga"
        data=(Bake.DEST/variant/name).read_bytes()
        assert sha256(data).hexdigest()==receipt["files"][name]["sha256"]
        return np.frombuffer(data,dtype=np.uint8,offset=18).reshape(1024,1024,3)[:,:,::-1]
    xy=load_map("Normal").astype(float)/127.5-1.
    ao,rough,height=(load_map("ORH").astype(float)/255.).transpose(2,0,1)
    step=height*32.-16.
    dx,dy=[(np.roll(step,-1,axis)-np.roll(step,1,axis))/2.5 for axis in (1,0)]
    normal=unit(np.stack([-dx,-dy,np.ones_like(dx)],axis=-1))
    err=np.sqrt(np.mean(np.square(normal-xy)))
    assert err<.027 and np.min(ao)>.45 and np.min(rough)>.35 and np.max(rough)<.98
    assert np.max(abs(step))<16.
    rgb=load_map("Base")
    s=rgb.astype(np.float32)/255.
    linear=np.where(s<=.04045,s/12.92,((s+.055)/1.055)**2.4)
    print(kind,'linear mean',linear.mean(axis=(0,1),dtype=float).round(4),
          'height min/max mm',step.min().round(2),step.max().round(2),
          'normal RMS',round(float(err),4),'mean AO, rough',np.mean([ao,rough],axis=(1,2)).round(3))
    levels=[np.dstack((linear,linear[:,:,0]))]
    for _ in range(10):
        n=len(levels[-1])//2
        levels.append(levels[-1].reshape(n,2,n,2,4).mean((1,3)))
    return levels


AXES=np.array(Bedrock.FRAMES)


def charts(p,n,jac,levels):
    aspect=n[:,:2]@np.array([[-.907735,.419543],[-.419543,-.907735]])
    w=u(.20,.80,aspect[:,0]**2/np.maximum(1.e-5,(aspect**2).sum(axis=1)))
    d=np.array([[.53,-.83,.45],[-.37,.21,1.17]])
    phase=p@d.T
    bend=np.array([.135,.049])
    out=np.zeros_like(p)
    condition=np.zeros(len(p))
    for i,b in enumerate((w,1.-w)):
        a=AXES[i,(aspect[:,i]<0).astype(int)]
        uv=((a@p[:,:,None])[:,:,0]+np.sin(phase)*bend)/1.28
        grad=a+(np.cos(phase)*bend)[:,:,None]*d
        sv=np.linalg.svd(grad-(grad@n[:,:,None])*n[:,None,:],compute_uv=False)
        condition+=b*sv[:,0]/sv[:,1]
        dx,dy=np.swapaxes(grad@jac.transpose(0,2,1),1,2).transpose(1,0,2)/1.28
        out+=b[:,None]*read(levels,uv,dx,dy,0)[0][:,:3]
    return out,condition,w


def directional(signal,jac):
    # Remove screen foreshortening by solving for the texture gradient on
    # the physical face. Report the second angular harmonic after removing
    # low frequencies. Compare it on exactly the same pixels.
    y,x=np.gradient(residual(signal.reshape(120,144),5.))
    normal=unit(np.cross(jac[:,0],jac[:,1]))
    east=unit(np.stack([normal[:,1],-normal[:,0],np.zeros(len(jac))],axis=1))
    uv=np.stack([east,np.cross(normal,east)],axis=-1)
    gradient=np.linalg.solve(jac@uv,np.stack([x.ravel(),y.ravel()],axis=1)[:,:,None])[:,:,0]
    complex_slope=gradient[:,0]+1j*gradient[:,1]
    power=abs(np.mean(complex_slope**2))
    return power/np.mean(abs(complex_slope)**2),np.sqrt(power)


def main(root):
    maps=(pyramid(Bake.DEST/"Escarpment/T_Fissure_Field.tga",1024),
          pyramid(Bake.DEST/"Fracture/T_Fracture_Field.tga",2048))
    fine=section("Gneiss")
    stone=section("Granofels")
    for (job,num,eye,target),case in zip(SHOTS,CASES):
        measured=[]
        g=load(case[2],case[4],(257,257,12),"<f4").astype(float)
        folder=root/("BookRoute-118-WildwoodWalk"+job)/"Saved/Screenshots/WindowsEditor"
        shots=[np.asarray(Image.open(folder/f"ScreenShot{num+i:05d}.png"))[:,:,:3].astype(float) for i in (0,1)]
        for l,t in [(496,72),(912,96),(472,330),(880,412)]:
            r,b=l+288,t+240
            step=2
            p,n,jac=terrain(g,eye,target,(l,t,r,b),step)
            site=field(p,g)
            f,ratio,tilt,lod=evaluate(p,n,jac,maps)
            vc,condition,w=charts(p,n,jac,fine)
            v2,_,_=charts(p,n,jac,stone)
            print(job,l,t,"hard rock deposit",np.round(site[:,[2,3,5]].mean(0),2),
                  "N",np.round(n.mean(0),2),"weight",w.mean().round(2),
                  "cond",np.percentile(condition,[5,50,95]).round(2),
                  "mips",np.percentile(lod,[5,50,95]).round(2))
            aspect=[directional(c@Y,jac) for c in (vc,v2)]
            spread=[np.std(c@Y) for c in (vc,v2)]
            mineral=[np.std(f*ratio*(c@Y)) for c in (vc,v2)]
            print("angular and absolute direction",np.round(aspect,3),"std",np.round(spread,4),
                  "with joints",np.round(mineral,4))
            assert spread[0]>spread[1]>.010
            assert mineral[1]>.53*mineral[0]
            measured.append(aspect)
            for shot in shots:
                a=shot[t:b:step,l:r:step]
                def flat(x):
                    return residual(x.reshape(a.shape[:2]),5.).ravel()
                y=flat(a@Y)
                scores=[np.corrcoef(y,flat(z))[0,1] for z in (f,ratio,vc@Y,f*ratio*(vc@Y),tilt)]
                print("corr Fissure, joints, Gneiss, product, tilt",np.round(scores,3))
                assert scores[2]>(.68 if job=="RoamC" else .24)
        avg=np.mean(measured,axis=0)
        print("means",avg.round(3))
        assert avg[1,0]<avg[0,0] and avg[1,1]<avg[0,1]*.6


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence",type=Path,required=True,help="Root containing BookRoute captures")
    main(parser.parse_args().evidence)
