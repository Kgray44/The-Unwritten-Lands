"""Isolate near habitat and projected Swale transitions on two frozen landscapes.

The same dry 2.4 m patch is examined at increasing metre footprints. No
lighting, foliage, bank fit, streaming, compressed mips or timing estimates.
"""
import numpy as np

from UnderstoryScale import Bake,CASES,LitterScale,duff,ground,load,walk_back,u
from SwaleScale import BOXES,material,pose,profile,weight

TAIL=(.016,.028,.04,.045,.055,.065,.076,.088,.1,.111,.121,.14,.18,.24)


def projection(levels):
    def sample(pos,foot):
        uv,signals=ground(pos,foot)
        x,y,g,w,tx,ty=signals
        # Test the same isotropic screen footprint as the legacy walk-back.
        dx=np.column_stack((foot,np.zeros_like(foot)))
        dy=dx[:,::-1]
        t=weight(dx,dy,pos[:,2])
        if not np.any(t):
            return uv,signals
        assert np.min(foot[t>0.])>=.045
        q=pos[:,:2]+pos[:,2:]*[.14,-.19]
        pigment,_=profile(levels,q,dx,dy)
        delta=t*(pigment-y)
        return uv+delta[:,None]*[.027,-.066],(x,y+delta,g*(1.-t),w*(1.-t),tx*(1.-t),ty*(1.-t))
    return sample


def joint_cost():
    # Width for litter uses unprojected XY. Sweep synthetic inclinations
    # across the eligible slope interval, including grazing views.
    rng=np.random.default_rng(21542)
    n=90000
    dx,dy=rng.normal(size=(2,n,2))
    widths=np.exp(rng.uniform(np.log(.002),np.log(.22),size=n))
    scale=widths/np.maximum(np.linalg.norm(dx,axis=1),np.linalg.norm(dy,axis=1))
    dx*=scale[:,None]
    dy*=scale[:,None]
    axis=rng.uniform(-np.pi,np.pi,n)
    grad=np.column_stack((np.sin(axis),np.cos(axis)))
    grad*=rng.uniform(0.,np.tan(np.arccos(.76)),n)[:,None]
    def project(v):
        return v+np.sum(v*grad,axis=1,keepdims=True)*[.14,-.19]
    t=weight(project(dx),project(dy),np.full(n,12.))
    assert np.any(t==1.) and np.any((t>0.)&(t<1.))
    assert not np.any((t>0.)&(widths<.016))
    print(n,"inclined footprints, overlap of close atlas and far relief",np.sum((t>0.)&(widths<.016)))


def divide(g):
    # Exact 83 degree camera and four reference windows from Divide 35.
    # Only support is needed here. At zero tint and zero atlas the two
    # programs agree for all species and all ground/vegetation masks.
    for box in BOXES:
        p=pose(box,g)[0]
        left,top,right,bottom=box
        sy,sx=np.gradient(p[:,:2].reshape(bottom-top,right-left,2),axis=(0,1))
        width=np.maximum(np.linalg.norm(sx,axis=2),np.linalg.norm(sy,axis=2))
        t=u(.045,.121,width)
        print("Divide",box,len(p),"active atlas / possible tint",np.sum(width<.016),np.sum(t<1.))
        assert np.all(width>=.016) and np.all(t==1.)


def main():
    joint_cost()
    maps=LitterScale.maps(Bake.DEST/"Litter")
    project=projection(material())
    substrate=duff()
    for name,cover,grid,cd,gd,points in CASES:
        a=load(cover,cd,(513,513,4),np.uint8)
        g=load(grid,gd,(257,257,12),"<f4").astype(float)
        if name=="Drumlins":
            divide(g)
        for point in points[:2]:
            history=walk_back(a,g,maps,substrate,point,project,TAIL,fade=True)
            control,combined=history.T
            steps=np.abs(np.diff(combined))
            print(name,point,"unlit Y from atlas to 24 cm per px",np.round(history.T,5))
            print("max mean Y step, beyond atlas, at distance",
                  np.round([steps.max(),steps[3:].max(),steps[6:].max()],6))
            assert np.isfinite(history).all()
            assert np.array_equal(combined[-4:],control[-4:])
            assert steps[6:].max()<.002
            if point==points[0]:
                assert combined[0]<control[0]-.012
                assert np.ptp(combined[:5])<.01 and steps.max()<.009
            else:
                assert np.array_equal(control,combined)


if __name__=="__main__":
    main()
