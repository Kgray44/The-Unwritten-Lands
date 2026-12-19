"""Use the binary stdout of FractureSurvey.cpp. This is a source texture
filtering estimate at the ForestD player poses, without a lighting model,
occlusion, cooked compression, real streamed levels or a measured camera.
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[3]))
import numpy as np
from Tools.Verdant.Aesthetica import Bake,Escarpment as E
u = Bake.smooth
def unit(v):return v/np.linalg.norm(v,axis=-1,keepdims=True)

def field(p,data):
    xy=np.clip(p[:,:2]/4+128,0,255.9999999)
    i,j=xy.astype(int).T
    x,y=(xy-xy.astype(int)).T
    f=(x+y>1).astype(int)
    return (data[j+f,i+f]*np.abs(1-x-y)[:,None]+data[j,i+1]*np.minimum(x,1-y)[:,None]+data[j+1,i]*np.minimum(y,1-x)[:,None])
views = [(7,(28.576,0,7.995),(793,364,842,381)),(11,(43.626,0,6.63),(878,283,919,313)),(12,(47.867,0,6.25),(900,264,950,300))]
def rays(eye,rect,grid,ns):
    h=grid[:,:,0]
    x1,y1,x2,y2=rect
    yy,xx=np.mgrid[y1:y2,x1:x2].reshape(2,-1)
    d=np.column_stack((np.ones_like(xx),(xx-639.5)/640,(359.5-yy)/640))
    high=np.full(len(d),200.)
    for s in range(0,180,2):
        p=eye+d*s
        hit=p[:,2]<=field(p,grid[:,:,:1])[:,0]
        high=np.where(hit & (high==200),s,high)
    low=high-2
    for _ in range(17):
        t=(low+high)*.5
        p=eye+d*t[:,None]
        hit=p[:,2]<=field(p,grid[:,:,:1])[:,0]
        high=np.where(hit,t,high);low=np.where(hit,low,t)
    p=eye+d*high[:,None]
    n=unit(field(p,ns))
    i,j=np.floor(p[:,:2]/4+128).astype(int).T
    f=((p[:,0]+p[:,1])/4+256-i-j>1.).astype(int)
    a,b,c=h[j+f,i+f],h[j,i+1],h[j+1,i]
    normal=unit(np.column_stack((np.where(f,c-a,a-b),np.where(f,b-a,a-c),np.full(len(p),4.))))
    dd=[]
    for axis in (np.array([0,1/640,0]),np.array([0,0,-1/640])):
        dd.append(high[:,None]*(axis-d*((normal@axis)/np.sum(d*normal,axis=1))[:,None]))
    jac=np.stack(dd,axis=1)
    good=(high<170.) & (p[:,2]>0.) & (field(p,grid)[:,1]>26)
    good &= (p[:,0]>=68)&(p[:,0]<=180)&(p[:,1]>=8)&(p[:,1]<=32)
    return p,n,jac,good


def pyramid(raw,n):
    image = np.fromfile(raw,offset=18,dtype=np.uint8).reshape(n,n,4)[:,:,[2,1,0,3]].astype(np.float32)/255.
    levels = [image]
    while n>1:
        n//=2
        levels.append(levels[-1].reshape(n,2,n,2,4).mean((1,3)))
    return levels


def read(levels,uv,dx,dy,minimum):
    # Conservative isotropic trilinear estimate. No BC7 or anisotropy model.
    span=np.maximum(np.linalg.norm(dx,axis=1),np.linalg.norm(dy,axis=1))
    level=np.clip(np.log2(np.maximum(1.,span*len(levels[0]))),minimum,len(levels)-1)
    out=np.zeros((len(uv),4))
    for i,image in enumerate(levels):
        weight=1.-np.abs(level-i)
        k=weight>0.
        if not k.any():continue
        st=uv[k]*len(image)-.5
        x,y=np.floor(st).astype(int).T
        a,b=(st-np.floor(st)).T
        for j,r in enumerate((1.-a,a)):
            for l,t in enumerate((1.-b,b)):
                out[k]+=image[(y+l)%len(image),(x+j)%len(image)]*(weight[k]*r*t)[:,None]
    return out,level


def evaluate(p,n,jac,maps,minimum=0):
    dip=unit(E.DIP)
    axes=unit(np.array(E.AXES))
    x,y=np.square(n@np.cross(axes,dip).T).T
    w=u(.225,.775,x/np.maximum(x+y,1.e-6))
    old,new=np.zeros((2,len(p)))
    tilt=np.zeros_like(p)
    lod=np.zeros(len(p))
    for i,(axis,share) in enumerate(zip(axes,(w,1.-w))):
        a,b=.187*axis+.093*dip,-.137*axis+.269*dip
        fold=p@np.stack((a,b),axis=1)
        basis=np.stack((axis,dip),axis=1)
        def project(matrix):
            q=p@basis+np.sin(fold)@matrix
            grad=basis+(np.stack((a,b),axis=1)*np.cos(fold)[:,None,:])@matrix
            uv=jac@grad
            return q,uv[:,0],uv[:,1],grad
        q,dx,dy,_=project(np.diag([.88,.52]))
        uv=q/24.+((.37,.21),(.68,.87))[i]
        small,_=read(maps[0],uv,dx/24.,dy/24.,0)
        mirror=np.array([-.437,.437])
        large,_=read(maps[0],uv*mirror+[.17,.56],dx*mirror/24.,dy*mirror/24.,0)
        old+=share*(.58*small[:,2]+.42*large[:,2])
        q,dx,dy,grad=project(np.array([[1.42,-.18],[.43,.92]]))
        uv=q/12.8+((.13,.41),(.72,.27))[i]
        detail,mip=read(maps[1],uv,dx/12.8,dy/12.8,minimum)
        lod+=share*mip
        new+=share*detail[:,2]
        v=detail[:,:2]*2.-1.
        slope=v/np.sqrt(np.maximum(.29,1.-(v*v).sum(1)))[:,None]
        tilt+=share[:,None]*(grad@slope[:,:,None])[:,:,0]
    width=np.linalg.svd(jac,compute_uv=False)[:,1]
    fade=1.-u(.135,.38,width)
    normal=tilt-n*np.sum(tilt*n,axis=1)[:,None]
    factor=1.+fade*(np.clip(.16+1.36*new,.31,1.31)-1.)
    return np.clip(.36+1.17*old,.42,1.41),factor,fade*np.linalg.norm(normal,axis=1),lod


def toe_weight(p,n,grid):
    # For this interval vcDryLand and veBluff are both zero. The route
    # misses the carved channel and uses full mix defaults. Verify that
    # even the largest possible filtered field cannot activate loose scree.
    data=field(p,grid)
    assert np.all((p[:,2]>0.) & (p[:,2]<=1.) & (data[:,1]>26.))
    delta=data[:,2]
    talus=grid[:,:,4]
    fines=np.maximum(0.,grid[:,:,5]-talus)
    packed=.5+.5*(talus-fines)/(.12+talus+fines)
    v=field(p,packed[:,:,None])[:,0]
    grade=1.-n[:,2]
    loose=np.maximum(u(.52,.86,v),.61*(1.-u(.14,.48,v)))*(1.-u(.27,.51,grade))
    # Each field is a weighted mean of values between -.5 and .5.
    weight=u(.04,.32,p[:,2])*u(.08,.245,grade)*(1.-u(.0158,.017,delta))
    assert np.all(loose[weight>0.]*(1.+.5*(.61+.38+.26))<.085)
    assert np.all(weight[delta>=.017]==0.)
    return weight


def study(path):
    grid=np.fromfile(path,dtype="<f8").reshape(257,257,6)
    dy,dx=np.gradient(grid[:,:,0],4.)
    ns=unit(np.stack((-dx,-dy,np.ones_like(dx)),axis=-1))
    maps=(pyramid(Bake.DEST/"Escarpment/T_Fissure_Field.tga",1024),
          pyramid(Bake.DEST/"Fracture/T_Fracture_Field.tga",2048))
    for frame,eye,rect in views:
        p,n,jac,clear=rays(eye,rect,grid,ns)
        assert clear.all()
        old,ratio,tilt,lod=evaluate(p,n,jac,maps)
        low=evaluate(p,n,jac,maps,4)[1]
        span=np.median(np.linalg.svd(jac,compute_uv=False),axis=0)
        assert (old*ratio).std()/(old*ratio).mean() > old.std()/old.mean()
        print(frame,"m",span.round(3),"mineral mean/cv before and after",
              [(round(float(a.mean()),3),round(float(a.std()/a.mean()),3)) for a in (old,old*ratio)],
              "tilt median",np.median(tilt).round(3),"mips",np.percentile(lod,[5,50,95]).round(2),
              "128 mean delta",np.abs(low-ratio).mean().round(5))
        p,n,jac,clear=rays(eye,(720,366,850,442),grid,ns)
        toe=clear&(p[:,2]<=1.)&(n[:,2]<.82)
        weight=toe_weight(p[toe],n[toe],grid)
        _,ratio,tilt,lod=evaluate(p[toe],n[toe],jac[toe],maps)
        applied=1.+(ratio-1.)*weight
        exposed=weight>0.
        assert exposed.any() and not exposed.all() and np.all(applied[~exposed]==1.)
        print(frame,"toe,stone",toe.sum(),exposed.sum(),"mip",np.median(lod[exposed]).round(2),
              "weighted range",np.percentile(applied[exposed],[5,50,95]).round(3))
    # Synthetic 80 m bedding transect, including sub-centimetre inspection.
    x=np.arange(-40.,40.,.025)+95.
    p=np.stack([x,np.full_like(x,18.),9.-.09*(x-95.)],axis=1)
    n=np.tile(unit(np.array([.13,-1.,.59])),(len(x),1))
    axes=np.stack((unit(np.array([1.,0.,-.09])),unit(np.cross(n[0],[1.,0.,-.09]))))
    for size in (.002,.025,.09,.16,.28,.40):
        old,ratio,tilt,_=evaluate(p,n,np.tile(axes*size,(len(p),1,1)),maps)
        corr=np.corrcoef(ratio[512:],ratio[:-512])[0,1] if size<.38 else None
        print(size,"m/pixel, 12.8m repeat",round(corr,3) if corr is not None else "off","detail std",ratio.std().round(4),
              "tilt p95",np.percentile(tilt,95).round(3))
        if size==.40: assert np.all(ratio==1.)
    # Look for a shifted or oblique recurrence as well as the nominal
    # tile length. This is a transect diagnostic, not a visual judgement.
    for angle in (0.,.43,1.21,1.57,-.61):
        direction=axes[0]*np.cos(angle)+axes[1]*np.sin(angle)
        trace=np.array([95.,18.,9.])+(x[:,None]-95.)*direction
        _,signal,_,_=evaluate(trace,n,np.tile(axes*.09,(len(p),1,1)),maps)
        peaks=[(np.corrcoef(signal[lag:],signal[:-lag])[0,1],lag*.025) for lag in range(320,721,4)]
        print("angle rad",angle,"max correlation and lag m",np.round(max(peaks),3))


if __name__=="__main__":
    study(Path(sys.argv[1]))
