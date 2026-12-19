"""Static visibility through a 90-degree square lens looking straight up.

Source L1 triangles, two-sided and alpha-tested. Fraction of the fixed
lens, no weather, lighting, fog or inferred sky from crown extent.
"""
import Enclosure as E

np=E.np
Side=24
Coord=(np.arange(Side)+.5)*(2./Side)-1.
X,Y=np.meshgrid(Coord,Coord)
Ray=np.column_stack((X.ravel(),Y.ravel(),np.ones(Side*Side)))


class Zenith:
    def __init__(self,eye,land,optical=1.58):
        self.optical=optical
        h=np.arange(.25,20.01,.25)[:,None]
        a,b=eye[:2,None,None]+h*Ray[:,:2].T[:,None,:]
        ground=E.ground(land,a,b)-eye[2]-optical
        self.terrain=np.min(np.where(ground>=h,h,np.inf),axis=0)
        self.depth=np.full(Side*Side,np.inf)

    def add(self,tri,uv,family,alpha):
        # Frustum clipping is conservative. Use whole-screen bounds only
        # for triangles straddling the eye plane, never a false occultation.
        z=tri[:,:,2]-self.optical
        ok=np.any(z>0.,axis=1)
        if not ok.any():
            return
        q=tri[ok].copy()
        q[:,:,2]=z[ok]
        st=uv[ok]
        near=q[:,:,2].min(axis=1)
        far=q[:,:,2].max(axis=1)
        ok=(near<20.)&(np.maximum(q[:,:,:2].min(axis=1),-q[:,:,:2].max(axis=1))<=far[:,None]).all(axis=1)
        if not ok.any():
            return
        q,st,near=q[ok],st[ok],near[ok]
        pos=q[:,:,:2]/np.maximum(q[:,:,2:],1.e-8)
        bounds=np.clip((pos+1.)*(Side*.5)-.5,-1.,Side)
        low=np.maximum(0,np.ceil(bounds.min(axis=1)).astype(int))
        high=np.minimum(Side-1,np.floor(bounds.max(axis=1)).astype(int))
        low[near<=0.]=0
        high[near<=0.]=Side-1
        size=np.maximum(high-low+1,0)
        count=size[:,0]*size[:,1]
        t=np.repeat(np.arange(len(q)),count)
        if not t.size:
            return
        n=np.arange(t.size)-(np.cumsum(count)-count)[t]
        cell=low[t,0]+n%size[t,0]+(low[t,1]+n//size[t,0])*Side
        a,b,c=q[t].transpose(1,0,2)
        ray=Ray[cell]
        e,f=b-a,c-a
        cross=np.cross(ray,f)
        def dot(x,y):
            return np.einsum("ij,ij->i",x,y)
        det=dot(e,cross)
        valid=np.abs(det)>1.e-13
        det[~valid]=1.
        u=-dot(a,cross)/det
        side=np.cross(-a,e)
        v=dot(ray,side)/det
        depth=dot(f,side)/det
        valid&=(u>=0.)&(v>=0.)&(u+v<=1.)&(depth>0.)&(depth<=20.)
        if valid.any():
            bary=np.column_stack((1.-u-v,u,v))
            coord=np.einsum("ki,kij->kj",bary[valid],st[t[valid]])
            keep=E.accepts(coord,family,alpha)
            np.minimum.at(self.depth,cell[valid][keep],depth[valid][keep])

    def report(self):
        foliage=(self.depth<self.terrain)
        ground=np.isfinite(self.terrain)&~foliage
        return ((~(ground|foliage)).mean(),foliage.mean(),ground.mean())


def validate():
    zero=np.zeros((257,257))
    lens=Zenith(np.zeros(3),zero)
    assert lens.report()==(1.,0.,0.)
    slab=np.array([[[-3.,-3.,3.58],[3.,-3.,3.58],[3.,3.,3.58]],
                   [[-3.,-3.,3.58],[3.,3.,3.58],[-3.,3.,3.58]]])
    lens.add(slab,np.zeros_like(slab[:,:,:2]),0,None)
    assert lens.report()==(0.,1.,0.) and np.allclose(lens.depth,2.)
