"""Ground-only sightlines, not a UE capture. See BermScale for limits."""
from hashlib import sha256
import numpy as np

from BermScale import Bake, DIGEST, field, u, weights

TILL = "c9aa69e9913f72eb764a23e9dfdb979f961ced528a191977c2ef31d667681c57"
EYE = np.array([-300.485281,288.485281,4.605995])
YAW = -45.
STEP = np.array([1.,-1.,0.])/np.sqrt(2.)


def rays(g,eye,yaw,pitch,px,py):
    """Intersect both canonical faces per cell, including the first bank.
    Use the derivative of each visible face at the sample, not a derivative
    across occluded ground. Only local rays up to 24 m are needed here.
    """
    a,b = np.deg2rad([yaw,pitch])
    f = np.array([np.cos(a)*np.cos(b),np.sin(a)*np.cos(b),np.sin(b)])
    r = np.array([-np.sin(a),np.cos(a),0.])
    k = np.tan(np.deg2rad(41.5))/640.
    dx,dy = k*r,-k*np.cross(f,r)
    d = f+(px[:,None]-639.5)*dx+(py[:,None]-359.5)*dy
    nearest = np.full(len(d),np.inf)
    normal = np.zeros_like(d)
    x,y = np.floor(eye[:2]/4.).astype(int)+128
    for j in range(y-7,y+8):
        for i in range(x-7,x+8):
            for offset,h in ((0,1),(1,-1)):
                o = np.array([4.*(i+offset-128),4.*(j+offset-128),g[j+offset,i+offset,0]])
                n = np.array([(o[2]-g[j+offset,i+offset+h,0])/(4*h),
                              (o[2]-g[j+offset+h,i+offset,0])/(4*h),1.])
                den = d@n
                t = ((o-eye)@n)/np.where(abs(den)<1.e-11,1.,den)
                a1 = ((eye[0]-o[0])+d[:,0]*t)*h
                a2 = ((eye[1]-o[1])+d[:,1]*t)*h
                ok = (den<-.00001)&(t>.05)&(t<nearest)&(a1>=-1.e-7)&(a2>=-1.e-7)&(a1+a2<=4.0000001)
                nearest[ok] = t[ok]
                normal[ok] = n
    ok = nearest*np.linalg.norm(d,axis=1)<24.
    t,d,n = nearest[ok],d[ok],normal[ok]
    p = eye+t[:,None]*d
    support = field(p,g)
    assert np.all(abs(support[:,0]-p[:,2])<.00001) and np.all(support[:,1]>26.)
    def project(v):
        j = t[:,None]*(v-d*((n@v)/np.sum(n*d,axis=1))[:,None])
        return j[:,:2]+j[:,2:]*[.14,-.19]
    x,y = project(dx),project(dy)
    foot = np.maximum(np.linalg.norm(x,axis=1),np.linalg.norm(y,axis=1))
    width = np.maximum(np.sqrt(abs(x[:,0]*y[:,1]-x[:,1]*y[:,0])),
                       .16*np.sqrt(((x*x)+(y*y)).sum(axis=1)))
    return ok,p,support,foot,width


def analyse(g,eye,pitch,yaw=YAW):
    y,x = np.mgrid[4:720:8,4:1280:8].reshape(2,-1)
    px,py = np.append(x,639.5),np.append(y,359.5)
    ok,p,s,foot,width = rays(g,eye,yaw,pitch,px,py)
    near = 1.-u(.009,.052,np.maximum(width,.34*foot))
    # Do not infer the distant Drift mix from unwarped soil signals.
    mask,_,sort = weights(s,p,foot)
    exposed = (mask>.5)&(near>.5)&(width<=.045)
    exposed[-1] = False  # The centreline is an additional diagnostic.
    visible = np.count_nonzero(exposed)
    print("eye",np.round(eye,3),"pitch",pitch,"ground hits",len(p)-int(ok[-1]),"near selected",visible,
          "near coarse",np.count_nonzero(exposed&(sort>.5)))
    if ok[-1]:
        print("centre",np.round(p[-1],3),"range",round(np.linalg.norm(p[-1]-eye),3),
              "span mm",round(foot[-1]*1000,1),"mask",round(mask[-1],3),"voNear",round(near[-1],3))
    else:
        print("centre clear to 24 m")
    return visible,np.count_nonzero(exposed&(sort>.5))


def run():
    for name,digest,k in (("TillA",TILL,12),("BermA",DIGEST,15)):
        path = Bake.DEST/"Storm204B"/(name+".bin")
        assert sha256(path.read_bytes()).hexdigest()==digest
        g = np.fromfile(path,"<f4").reshape(257,257,k).astype(float)
        print(name)
        near,coarse = analyse(g,EYE,-.267)
        assert coarse==0 and (near>1800 if k==15 else near==0)
        for shift in (6.,9.,12.):
            eye = EYE+shift*STEP
            eye[2] = field(eye[None,:],g)[0,0]+1.72
            count,_ = analyse(g,eye,-38.)
            if shift==9. and k==15:
                assert count>12000
        # A second view looking across the actually coarser layer 4 m south.
        eye = np.array([-292.,278.,0.])
        eye[2] = field(eye[None,:],g)[0,0]+1.72
        _,coarse = analyse(g,eye,-42.,-90.)
        if k==15:
            assert coarse>1500


if __name__=="__main__":
    run()
