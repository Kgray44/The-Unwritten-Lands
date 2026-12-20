"""A63 basal geometry cross-check. Analytic until the C++ exports arrive.
Measure only intersection lines of shaft and root triangles, never infer
screen visibility or lighting. Inputs match neutral BirchModel.cpp cases.
"""
from pathlib import Path
import sys
import numpy as np
from BirchLight import lineage,ray,tau,UP,clip,unit


def tint(z,n):
    t=np.clip((z-10.)/143.,0.,1.)
    bark=np.array([.132,.086,.060])
    paper=np.array([.458,.396,.318])
    return (bark+(paper-bark)*(t*t*(3.-2.*t))[...,None])*(.94+.09*n)[...,None]


def geometry(i,l):
    d=lineage(i)
    def s(j):return 2.*d(j)-1.
    rings=(20,10,7)[l]
    pts=[]
    header=[]
    roots=[]
    def join(f,start,n):
        for j in range(n):
            a=start+j
            f.extend(((a,a+n+1,a+1),(a+1,a+n+1,a+n+2)))
    # Exact symbolic controls for the three neutral-axis lower sections.
    for z in (-54.,0.,15.,31.,56.):
        start=len(pts)
        for j in range(rings+1):
            a=tau*(j%rings)/rings
            scallop=.063*np.sin(7*a+.017*z)+.045*np.cos(3*a-.011*z)
            flare=.22*clip(1.-abs(z-6.)/45.)*np.cos(7*a-tau*d(7)-.5*tau)
            radius=16. if z==56. else (16.+13*clip(1.-max(0.,z)/56.)**2)*(1.+scallop+flare)
            v=ray(a)*radius+[4.,-2.,z]
            pts.append((*v,0.,j/rings,(z+72.)*.01))
        if start:join(header,start-rings-1,rings)
    n=(8,6,4)[l]
    for j in range(7):
        angle=tau*(d(60)+(j+.21*s(61+j))/7.)
        slope=np.array([.24,.32,0.])
        vigour=clip(.50+.42*s(70+j)+.23*(ray(angle)@slope))
        width=.86*(5.+5.3*vigour)
        length=70.+37.*vigour
        bend=.22*s(78+j)
        curve=np.array([
            ray(angle)*8.+[4.,-2.,25.+18.*vigour],
            ray(angle+bend*.38)*21.+[4.,-2.,11.+17.*vigour],
            ray(angle+bend)*(.46*length)+UP*(1.+10.*vigour+3.*s(88+j)),
            ray(angle-.37*bend)*(.72*length)-UP*(.23*length),
            ray(angle+.25*bend)*length])
        curve[1:,:2]*=.78
        curve[1:4,2]+=.32*(curve[1:4]@slope)
        curve[4,2]=-.56*np.linalg.norm(curve[4,:2])-2.
        dist=0.
        for k,p in enumerate(curve):
            if k:dist+=np.linalg.norm(p-curve[k-1])
            delta=curve[min(4,k+1)]-curve[max(k-1,0)]
            side=unit(np.cross(UP,delta))
            wide=unit(np.cross(delta,side))
            w=width*(.069 if k==4 else 1.-.19*k)
            bed=min(-.52*(np.linalg.norm(p[:2])+w)-3.,p[2]-1.1)
            start=len(pts)
            for a in range(n+1):
                theta=tau*(a%n)/n
                x,z=np.sin(theta),np.cos(theta)
                v=p+side*(w*x)
                v[2]=bed+(p[2]-bed)*(.5-.5*z)
                nz=unit(side*x-wide*z)[2]
                pts.append((*v,nz,a/n,dist*.01))
            if k:join(roots,start-n-1,n)
    return np.asarray(pts,dtype="<f4").astype(float),np.array(header),np.array(roots)


def emitted(folder,i,l,expected):
    from IndividualViews import read
    m=read(folder/f"302_{i}_{l}.bin")
    step=(21,11,8)[l]
    idx=np.r_[0:5*step,20*step:20*step+len(expected)-5*step]
    pts=np.column_stack((m.points[idx],m.normals[idx,2],m.uv[idx])).astype(float)
    assert np.abs(pts-expected).max()<.001
    np.testing.assert_allclose(m.colors[idx,:3],tint(pts[:,2],pts[:,3]),atol=.00001)
    candidate=folder/f"collar_{i}_{l}.bin"
    if candidate.exists():
        actual=read(candidate)
        assert actual.key==m.key
        for key in ("points","normals","tangents","uv","faces"):
            assert np.array_equal(getattr(actual,key),getattr(m,key))
        check=m.colors.copy()
        roots=idx[5*step:]
        check[roots,:3]=tint(m.points[roots,2].astype(float),np.zeros(len(roots)))
        np.testing.assert_allclose(actual.colors,check,atol=1.e-7,rtol=0.)
    # Confirm the correspondence on actual indexed triangles, not just
    # the apparent order of vertices.
    actual={tuple(t) for t in m.faces.tolist()}
    return pts,idx,actual


def intersect(pts,a,b):
    # Intersect each edge with the other triangle's plane and accept
    # only points on both surfaces. Use matched barycentric attributes.
    pa,pb=pts[a,:3],pts[b,:3]
    hit=((pa.max(1)[:,None,:]>=pb.min(1)) & (pa.min(1)[:,None,:]<=pb.max(1))).all(2)
    i,j=np.nonzero(hit)
    a,b=a[i],b[j]
    def cuts(x,y):
        p,q=pts[x,:3],pts[y,:3]
        h=q[:,1:]-q[:,:1]
        origin=q[:,0]
        norm=np.cross(h[:,0],h[:,1])
        signed=np.einsum('ijk,ik->ij',p-origin[:,None,:],norm)
        opposite=np.roll(signed,-1,axis=1)
        t=np.divide(signed,signed-opposite,out=np.full_like(signed,-1.),
                    where=np.abs(signed-opposite)>1e-10)
        eye=np.eye(3)
        start=eye[None,:,:]
        left=start*(1.-t[:,:,None])+np.roll(start,-1,axis=1)*t[:,:,None]
        point=left@p
        inv=h.transpose(0,2,1)@np.linalg.inv(h@h.transpose(0,2,1))
        uv=(point-origin[:,None,:])@inv
        right=np.concatenate((1.-uv.sum(2,keepdims=True),uv),axis=2)
        keep=(t>=0.)&(t<=1.)&(right.min(2)>=-1e-8)
        return left,right,keep
    x,y,p=cuts(a,b)
    u,v,q=cuts(b,a)
    keep=np.concatenate((p,q),axis=1)
    valid=keep.sum(1)==2
    if not valid.any():raise ValueError("no interface")
    def ends(first,second):
        return np.concatenate((first,second),axis=1)[valid][keep[valid]].reshape(-1,2,3)
    return a[valid],b[valid],ends(x,v),ends(y,u)


def seams(i,l,folder=None):
    pts,a,b=geometry(i,l)
    if folder:
        pts,idx,actual=emitted(folder,i,l,pts)
        assert all(tuple(t) in actual for t in idx[np.concatenate((a,b))])
    a,b,x,y=intersect(pts,a,b)
    xyz=x@pts[a,:3]
    assert np.abs(xyz-y@pts[b,:3]).max()<1e-5
    length=np.linalg.norm((x[:,1:]-x[:,:1])@pts[a,:3],axis=2).ravel()
    def compare(field):
        return x@field[a]-y@field[b]
    def rgb(n):
        return np.rint(255.*tint(pts[:,2],n))
    return (xyz,length,compare(pts[:,5:6]),
            compare(rgb(pts[:,3])),compare(rgb(np.zeros(len(pts)))))


def measure(xyz,length,values,planes):
    # Intersect the parameter interval [0,1] of each segment with every
    # half-space above the dry terrain. A ridge is max(plane0,plane1).
    lo=np.zeros_like(length)
    hi=np.ones_like(length)
    for east,north in planes:
        d=xyz@np.array([-east,-north,1.])
        slope=d[:,1]-d[:,0]
        t=np.divide(-d[:,0],slope,out=np.zeros_like(length),where=slope!=0.)
        lo=np.where(slope>0.,np.maximum(lo,t),lo)
        hi=np.where(slope<0.,np.minimum(hi,t),hi)
        hi[(slope==0.)&(d[:,0]<=0.)]=0.
    lo,hi=lo.clip(0.,1.),hi.clip(0.,1.)
    weight=np.maximum(0.,hi-lo)*length
    assert weight.sum()>0.
    def average(v):
        # Absolute RGB and ribbon differences are piecewise linear.
        a=v[:,0]+(v[:,1]-v[:,0])*lo[:,None]
        b=v[:,0]+(v[:,1]-v[:,0])*hi[:,None]
        s=abs(a)+abs(b)
        triangle=np.divide(a*a+b*b,s,out=np.zeros_like(s),where=s>0.)
        return np.average(.5*np.where(a*b<0.,triangle,s).mean(1),weights=weight)
    return weight.sum()/100.,[average(v) for v in values]


def study(folder=None):
    if folder:
        exports=list(folder.glob("collar_*.bin"))
        if exports:
            assert all((folder/f"collar_{i}_{l}.bin").is_file() for i in range(4) for l in (0,1))
            print("checking 6501 colour outputs")
        else:print("control only, 6501 inferred")
    print("compiled export" if folder else "analytical vertex reconstruction")
    for l in (0,1):
        samples=[seams(i,l,folder) for i in range(4)]
        xyz,length,*values=map(np.concatenate,zip(*samples))
        for label,planes in (("flat",[(0.,0.)]),("matching",[(.24,.32)]),
                             ("downhill",[(-.24,-.32)]),("fold",[(.4,-.28),(-.4,-.28)])):
            distance,means=measure(xyz,length,values,planes)
            back,reverse=measure(xyz[:,::-1],length,[v[:,::-1] for v in values],planes[::-1])
            np.testing.assert_allclose([distance,*means],[back,*reverse],rtol=0.,atol=1.e-9)
            print("L",l,label,"m",round(distance,3),"V diff / RGB8 original / RGB8 NZ zero",np.round(means,4))
    if not folder:print("No UE or compiled mesh evidence")


if __name__=="__main__":study(Path(sys.argv[1]) if len(sys.argv)>1 else None)
