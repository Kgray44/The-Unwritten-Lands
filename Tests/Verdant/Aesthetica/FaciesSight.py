"""First exposed dry faces from the walking transect. Offline, no scenery.

Uncarved Terra at (32,0), 1.60 m above the walking surface, facing each cardinal axis,
90 degrees horizontal, 1280x720 with one ray per 8x8 block to 220 m
forward. Exclude sky, banks, submerged or mixed surfaces. Compare linear
section inputs with unit GrainRelief, dry, sea zero, 3 m wash limit.
No UE shading, geometry overlays, carved bed, vegetation, BC or streaming.
"""
from pathlib import Path
import sys

import numpy as np

from FaciesScale import Bake, field, geology, ground, sat, u
from FractureScale import E, evaluate, pyramid, read, unit


def first(grid,forward):
    # The camera stands on a grid vertex. Height along a given azimuth
    # is linear between crossings of the X, Y and X+Y families of edges.
    h = grid[:,:,0]
    eye = np.array([32.,0.,h[128,136]+1.60])
    px = np.arange(4,1280,8)
    py = np.arange(4,720,8)
    y = (px-639.5)/640.
    t = (359.5-py)/640.
    x0,y0 = forward
    dx,dy = x0-y*y0,y0+y*x0
    rates = np.abs(np.stack((dx,dy,dx+dy),axis=1))
    knots = (4.*np.arange(111)/rates[:,:,None]).reshape(len(y),-1)
    knots = np.sort(np.minimum(knots,220.),axis=1)
    xy = np.stack((eye[0]+dx[:,None]*knots,dy[:,None]*knots),axis=-1)
    floor = field(xy.reshape(-1,2),grid[:,:,:1]).reshape(knots.shape)
    diff = floor[:,None,:]-eye[2]-knots[:,None,:]*t[None,:,None]
    i,j = np.nonzero(np.any(diff>=0.,axis=2))
    b = np.argmax(diff[i,j]>=0.,axis=1)
    alpha = -diff[i,j,b-1]/(diff[i,j,b]-diff[i,j,b-1])
    distance = Bake.mix(knots[i,b-1],knots[i,b],alpha)
    d = np.column_stack((dx[i],dy[i],t[j]))
    p = eye+distance[:,None]*d
    data = field(p,grid)
    assert np.all(np.abs(data[:,0]-p[:,2])<1.e-7)
    sy,sx = np.gradient(h,4.)
    n = unit(field(p,unit(np.stack((-sx,-sy,np.ones_like(sx)),axis=2))))
    # Projection Jacobian uses the hit triangle, shading its smooth frame.
    a,b = np.floor(p[:,:2]/4.+128).astype(int).T
    f = ((p[:,0]+p[:,1])/4.+256-a-b>1.).astype(int)
    k,l,m = h[b+f,a+f],h[b,a+1],h[b+1,a]
    face = np.column_stack((np.where(f,m-k,k-l),np.where(f,l-k,k-m),np.full(len(k),4.)))
    def delta(v):
        return distance[:,None]*(v-d*((face@v)/np.sum(d*face,axis=1))[:,None])
    jac = np.stack((delta([-y0/640.,x0/640.,0.]),delta([0.,0.,-1./640])),axis=1)
    footprint = np.linalg.norm(jac[:,:,:2]+jac[:,:,2:]*[.14,-.19],axis=2).max(1)
    _,(x,y,z,*_) = ground(p,footprint)
    height,channel,hard,rock,_,dep,_,_ = data.T
    slope = 1.-n[:,2]
    loose = np.maximum(u(.52,.86,dep),.61*(1.-u(.14,.48,dep)))*(1.-u(.27,.51,slope))
    apron = u(.085,.82,loose*(1.+.61*x-.38*y+.26*z))
    weather = rock+.16*x+.09*y+.04*z
    outcrop = u(.20,.72,weather+.34*u(.10,.37,slope))*u(.035,.165,slope)*(1.-.84*apron)
    # At full ValleyMix the rock coverage replaces the old vertex test.
    mask = np.maximum(outcrop,u(.17,.38,slope)*(1.-apron))
    ok = (height>7.)&(channel>26.)&(slope>.17)&(mask>=1.)
    return eye,p[ok],n[ok],jac[ok],geology(hard[ok],x[ok],y[ok])


def oxide(p,width):
    q = p@np.array([[.031,-.022,.008],[0.,-.118*.087,.087]]).T
    layers = []
    for i in range(2):
        a,b = np.floor(q).astype(np.int32).view(np.uint32).T
        hx = a[:,None]+np.array([0,1,0,1],np.uint32)
        hy = b[:,None]+np.array([0,0,1,1],np.uint32)
        bits = hx*0x8da6b343 ^ hy*0xd8163841 ^ (0x7a114b53+i)
        bits = (bits^(bits>>16))*0x7feb352d
        bits ^= bits>>15
        h = (bits>>8)/16777216.-.5
        s,t = u(0.,1.,q-np.floor(q)).T
        row = Bake.mix(h[:,::2],h[:,1::2],s[:,None])
        layers.append(Bake.mix(row[:,0],row[:,1],t))
        q = p@np.array([[.089,.141,-.034],[-.057,.026,.238]]).T+layers[0][:,None]*[.93,-.58]
    a = layers[0]*(1.-u(1.6,5.1,width))
    b = layers[1]*(1.-u(.52,2.35,width))
    return Bake.colour([.123,.126,.122],[.174,.144,.110],sat(.46+.94*a-.61*b)),1.+.37*a+.32*b


def compare(p,n,jac,w,width,maps):
    # Width >= .041 m excludes the original 1.28 m detail from both.
    dip,axes = unit(E.DIP),unit(np.array(E.AXES))
    x,y = np.square(n@np.cross(axes,dip).T).T
    blend = u(.225,.775,x/np.maximum(x+y,1.e-6))
    size = np.stack((np.zeros(len(p)),w@[-.08,.19,-.20]))
    joint = np.stack((np.zeros(len(p)),w@[-.21,.06,.19]))
    mineral = np.stack((w@[[1.06,.985,.932],[.69,.79,.89],[.988,1.035,1.11]],
                        w@[[1.07,.86,.71],[.51,.63,.74],[.90,.94,.96]]))
    matter = np.zeros((2,len(p),2))
    tilt = np.zeros((2,len(p),3))
    joints = np.zeros(len(p))
    fade = 1.-u(.135,.38,width)
    for i,(axis,share) in enumerate(zip(axes,(blend,1.-blend))):
        basis = np.stack((axis,dip),axis=1)
        wave = np.stack((.187*axis+.093*dip,-.137*axis+.269*dip),axis=1)
        phase = p@wave
        def sample(index,matrix,scale,offset,mirror=False):
            q = (p@basis+np.sin(phase)@matrix)/scale+offset
            grad = basis+(wave*np.cos(phase)[:,None,:])@matrix
            uv = jac@grad/scale
            if mirror:
                q = q*[-.437,.437]+[.17,.56]
                uv *= [-.437,.437]
            raw = read(maps[index],q,uv[:,0],uv[:,1],0)[0]
            v = raw[:,:2]*2.-1.
            if mirror:
                v[:,0] *= -1.
            slope = v/np.sqrt(np.maximum(.28+.01*index,1.-(v*v).sum(1)))[:,None]
            return raw[:,2:],(grad@slope[:,:,None])[:,:,0]
        params = (0,np.diag([.88,.52]),24.,((.37,.21),(.68,.87))[i])
        small,g = sample(*params)
        large,h = sample(*params,mirror=True)
        field12,k = sample(1,np.array([[1.42,-.18],[.43,.92]]),12.8,((.13,.41),(.72,.27))[i])
        matter += ((.58+size[:,:,None])*small+(.42-size[:,:,None])*large)*share[:,None]
        section = (.79+size[:,:,None])*g+(.59-size[:,:,None])*h
        detail = (1.+joint[:,:,None])*k*fade[:,None]
        tilt += (1.52*.91*section+1.12*detail)*share[:,None]
        joints += field12[:,0]*share
    normal = tilt-(tilt*n).sum(2,keepdims=True)*n
    incline = np.degrees(np.arctan(3.15*.87*.78*np.linalg.norm(normal,axis=2)))
    colour,value = oxide(p,width)
    section = np.clip(.36+1.17*matter[:,:,0],.42,1.41)
    value = value*section
    split = .78*sat(2.4*(.938-matter[:,:,1]))
    retention = sat(.83+.16*split+.15*(1.-.93*matter[:,:,1]))
    fracture = np.clip(.16+1.36*joints,.31,1.31)
    factor = 1.+fade*(fracture+joint*(fracture-.86)-1.)
    rgb = np.maximum(.022,colour*mineral*value[:,:,None])*((1.-.31*split)*factor)[:,:,None]
    # Compare the neutral weights with the existing Fracture replay.
    old,ratio,_,_ = evaluate(p,n,jac,maps)
    assert np.allclose(old,section[0]) and np.allclose(ratio,factor[0])
    return rgb@[.2126,.7152,.0722],incline,np.abs(retention[1]-retention[0])


if __name__=="__main__":
    np.set_printoptions(precision=4,suppress=True)
    maps = (pyramid(Bake.DEST/"Escarpment/T_Fissure_Field.tga",1024),
            pyramid(Bake.DEST/"Fracture/T_Fracture_Field.tga",2048))
    for arg in sys.argv[1:]:
        grid = np.fromfile(arg,dtype="<f4").reshape(257,257,8).astype(float)
        hits = [first(grid,d) for d in ((1,0),(0,1),(-1,0),(0,-1))]
        eye = hits[0][0]
        p,n,jac,w = (np.concatenate(a) for a in list(zip(*hits))[1:])
        width = np.linalg.svd(jac,compute_uv=False)[:,1]
        ok = width>=.041
        counts = np.cumsum([len(hit[1]) for hit in hits])
        print(Path(arg).name,"eye",eye,"dry wall",len(p),"section +X/+Y/-X/-Y",
              [int(part.sum()) for part in np.split(ok,counts[:-1])])
        if not ok.any():
            continue
        y,angle,wet = compare(p[ok],n[ok],jac[ok],w[ok],width[ok],maps)
        assert np.all(np.isfinite(y)) and np.all((y>0.)&(y<1.)) and np.all(angle<90.)
        print("wet retention delta p95/max",np.percentile(wet,[95,100]))
        print("mean sandstone/slate/quartz",w[ok].mean(0),"Y and tilt p05/50/95",
              np.percentile(y,[5,50,95],axis=1).T,np.percentile(angle,[5,50,95],axis=1).T)
        for i,name in enumerate(("sandstone","slate","quartzite")):
            selected = w[ok,i]>.90
            if selected.any():
                print(name,int(selected.sum()),"median Y",np.median(y[:,selected],axis=1),
                      "p95 tilt",np.percentile(angle[:,selected],95,axis=1))
