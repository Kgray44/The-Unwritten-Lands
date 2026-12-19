"""Replay GroveArt's original fitted boulder edges against the dry terrain.

Use StoneContact.cpp stdout. No engine scene, bank fit, normals, lighting
or cooked LOD assumptions. All local and world distances below in metres.
"""
from hashlib import sha256
from pathlib import Path
import ast
import math
import random
import subprocess
import sys

import numpy as np
from Check import Bake, ROOT


def geometry():
    file = ROOT/"Tools/GroveArt.py"
    data = file.read_bytes().replace(b"\r",b"")
    pin = subprocess.check_output(["git","show","821f1e504cb418ea5e1e6fbc84b65e3b0e7e6d8b"],cwd=ROOT)
    assert sha256(pin).digest()==sha256(data).digest()
    source = ast.parse(data)
    allowed = {"_Mesh","_unit","_scale","_boulder"}
    source.body = [f for f in source.body if getattr(f,"name",None) in allowed]
    assert len(source.body)==4
    scope = {k:getattr(math,k) for k in ("cos","sin","sqrt","tau")}
    scope["Random"] = random.Random
    exec(compile(source,file.name,"exec"),scope)
    model = scope["_boulder"]()
    points = np.array(model.points)*.01
    # Original ring edges to follow uphill and downhill contacts.
    assert len(points)==115 and len(model.faces)==198
    ids = np.arange(114).reshape(6,19)[:,:18]
    return points[ids]


def field(rows,p,shader=False):
    # Float lookup against the same signed local diagonal as the generator.
    if shader:
        p = p.astype(np.float32)
    q = p[...,:2]*.25+128.
    ij = np.floor(q).astype(int)
    f = q-ij.astype(q.dtype)
    i,j = ij[...,0],ij[...,1]
    far = (f.sum(axis=-1)>1.).astype(int)
    assert min(i.min(),j.min())>=0 and max(i.max(),j.max())<256
    a,b,c = rows[j+far,i+far],rows[j,i+1],rows[j+1,i]
    def decode(z):
        if shader:
            z = z.astype(np.float32)/255.
            return np.rint(z[...,0]*255.)+256.*np.rint(z[...,1]*255.)-32768.
        return z[...,0]+256.*z[...,1]-32768.
    s,t = f[...,0],f[...,1]
    w,u,v = np.abs(1.-s-t),np.minimum(s,1.-t),np.minimum(t,1.-s)
    z = (w*decode(a)+u*decode(b)+v*decode(c))*.01
    dry = (w*a[...,3]+u*b[...,3]+v*c[...,3])/255.
    humid = (w*a[...,2]+u*b[...,2]+v*c[...,2])/255.
    return p[...,2]-z,dry,humid


def warp(points,footprint):
    """First three F1 tetrahedral components with an island at world zero."""
    p = points.astype(np.float32)
    out = np.zeros(len(p))
    freq = np.float32(1.34)
    for amplitude in (.12,.11,.054):
        q = p*freq
        cell = np.floor(q+q.sum(axis=1,keepdims=True)/3.)
        r = q-cell+cell.sum(axis=1,keepdims=True)/6.
        rank = (r>=r[:,[1,2,0]]).astype(np.float32)
        other = 1.-rank[:,[2,0,1]]
        c = np.stack((np.zeros_like(r),np.minimum(rank,other),
                      np.maximum(rank,other),np.ones_like(r)),axis=1)
        delta = r[:,None,:]-c+np.arange(4,dtype=np.float32)[None,:,None]/6.
        weight = np.maximum(.5-(delta**2).sum(axis=2),0.)**3
        x,y,z = (cell[:,None,:]+c).astype(np.int32).view(np.uint32).transpose(2,0,1)
        bits = x*0x8da6b343 ^ y*0xd8163841 ^ z*0xcb1ab31f
        bits = (bits^(bits>>16))*0x7feb352d
        bits ^= bits>>15
        h = (bits>>8).astype(np.float32)*(1./16777216.)-.5
        keep = 1.-Bake.smooth(.18,.65,footprint*freq)
        out += amplitude*keep*(weight*h).sum(axis=1)/np.maximum(.001,weight.sum(axis=1))
        freq *= np.float32(3.96)
    return out


def pigment(local,delta,dry,humid,grain,footprint):
    # Default ContactDirt from the duplicated original StoneDetail master.
    old = .92*(1.-Bake.smooth(.13,.39,local+grain))
    mix = (1.-Bake.smooth(.084,.19,footprint))*Bake.smooth(.02,.98,dry)
    altitude = local+mix*(.15+delta-local)
    new = .92*(1.-Bake.smooth(.13,.39,altitude+grain))*(1.+mix*(.51*humid-.51))
    return old,new


def inspect(name,rows,sites):
    if name=="845b1ddb":
        assert len(sites)==1910  # GENESIS_STONES on 117-WildwoodWalkA
    x,y,cm,sx,yaw,roll,sy,sz = sites.T
    near_ground = np.stack((x,y,.01*cm),axis=-1)
    assert np.max(np.abs(field(rows,near_ground)[0]))<.0000001
    # Transform the original vertex positions using Island.cpp's .15*sx
    # sink and the same roll sign used by Terra::Valley::Footing::Accept.
    pivot = np.stack((x,y,.01*cm-.15*sx),axis=1)
    angle = np.deg2rad(yaw)
    cy,syaw = np.cos(angle),np.sin(angle)
    cr,sr = np.cos(np.deg2rad(roll)),np.sin(np.deg2rad(roll))
    axis = np.stack((cy,syaw,0.*cy),axis=-1)*sx[:,None]
    across = np.stack((-syaw*cr,cy*cr,-sr),axis=-1)*sy[:,None]
    up = np.stack((-syaw*sr,cy*sr,cr),axis=-1)*sz[:,None]
    transform = np.stack((axis,across,up),axis=1)
    original = geometry()
    p = np.einsum("kjc,ncd->nkjd",original,transform)+pivot[:,None,None,:]
    gap,coverage,_ = field(rows,p)
    ready = (coverage.min(axis=(1,2))>.99999)
    assert ready.sum()>len(sites)*.48
    # Each vertical rib that actually emerges through a coarse triangle.
    cuts = (gap[:,:-1]<=0.)&(gap[:,1:]>0.)&ready[:,None,None]
    n,k,j = np.where(cuts)
    a,b = p[n,k,j],p[n,k+1,j]
    lo,hi = np.zeros(len(n)),np.ones(len(n))
    for _ in range(27):
        t = (lo+hi)*.5
        below = field(rows,a+(b-a)*t[:,None])[0]<0.
        lo,hi = np.where(below,t,lo),np.where(below,hi,t)
    point = a+(b-a)*hi[:,None]
    assert abs(field(rows,point)[0]).max()<.000001
    local = original[k,j,2]+(original[k+1,j,2]-original[k,j,2])*hi
    corrected,dry,humid = field(rows,point,True)
    assert np.abs(corrected).max()<.00015
    assert np.min(dry)>.999
    grain = warp(point,.004)
    old,new = pigment(local,corrected,dry,humid,grain,.004)
    weak = old<.25
    assert weak.sum()>len(point)*.2 and np.percentile(new,1)>.25
    for mask,width in ((dry*0.,.004),(dry,.19)):
        fallback = pigment(local,corrected,mask,humid,grain,width)
        assert np.array_equal(*fallback)
    print(name,"fully dry stones",ready.sum(),"intersections",len(n),
          "mud<.25 at ground",weak.sum(),"->",(new<.25).sum(),
          "old p05/50/95",np.percentile(old,[5,50,95]).round(3),
          "new",np.percentile(new,[5,50,95]).round(3),
          "max FP32 height delta mm",round(float(np.abs(corrected).max()*1000.),4))
    # How often is any part of the upper wall still painted as dirt?
    cap = (gap>.36)&ready[:,None,None]
    assert np.count_nonzero(cap)>0
    upper = p[cap]
    old_cap,new_cap = pigment(np.broadcast_to(original[:,:,2],gap.shape)[cap],
                              *field(rows,upper,True),warp(upper,.004),.004)
    assert (old_cap>.5).sum()>0 and (new_cap>.5).sum()==0
    print("dirt through .36 m",(old_cap>.5).sum(),"->",(new_cap>.5).sum(),"of",cap.sum())
    if name=="845b1ddb":
        for i in np.where(ready&(x>15.)&(x<95.)&(y>3.)&(y<22.))[0][:9]:
            print("right slope",np.round(pivot[i],3),"weak contacts",weak[n==i].sum(),"/",(n==i).sum())


def main(file):
    with Path(file).open(encoding="ascii") as f:
        for expected in ("845b1ddb","3f4774a5","e5254341"):
            name,count = f.readline().split()
            assert name==expected
            rows = np.loadtxt(f,max_rows=257*257,dtype=np.uint8).reshape(257,257,4)
            sites = np.loadtxt(f,max_rows=int(count))
            assert sites.shape==(int(count),8)
            inspect(name,rows,sites)
        assert not f.read().strip()


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    main(sys.argv[1])
