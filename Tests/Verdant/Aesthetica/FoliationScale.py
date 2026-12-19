"""Check the original volume gradient and the replacement in world metres.

No lighting model. Compare the same analytic field with tiny symmetric
differences, then isolate the effect of pixel pairs on a tangent plane.
"""
import numpy as np

from CatchmentScale import u


def volume(p,foot):
    height=np.zeros(len(p))
    gradient=np.zeros_like(p)
    freq=1.34
    for strength in (.034,.015,.005,.0019):
        keep=1.-u(.18,.65,foot*freq)
        if keep<=0.:
            break
        q=p*freq
        cell=np.floor(q+q.sum(axis=1,keepdims=True)/3.)
        r=q-cell+cell.sum(axis=1,keepdims=True)/6.
        less=(r>=np.roll(r,-1,axis=1)).astype(int)
        other=1-np.roll(less,1,axis=1)
        corner=np.stack((np.zeros_like(less),np.minimum(less,other),np.maximum(less,other),
                         np.ones_like(less)),axis=1)
        x=r[:,None,:]-corner+np.arange(4)[None,:,None]/6.
        w=np.maximum(0.,.5-(x*x).sum(axis=2))
        wt=w**3
        ids=cell.astype(np.int32).view(np.uint32)[:,None,:]+corner.astype(np.uint32)
        key=ids[:,:,0]*0x8da6b343 ^ ids[:,:,1]*0xd8163841 ^ ids[:,:,2]*0xcb1ab31f
        key=(key^(key>>16))*0x7feb352d
        key^=key>>15
        h=(key>>8)/16777216.-.5
        total=wt.sum(axis=1)
        scale=1./np.maximum(.001,total)
        mean=(wt*h).sum(axis=1)*scale
        height+=strength*keep*mean
        d=w*w*(h-(mean*(total>=.001))[:,None])
        gradient-=6.*freq*strength*keep*scale[:,None]*(x*d[:,:,None]).sum(axis=1)
        freq*=3.96
    return height,gradient


def contrast(a):
    d=abs(np.diff(a,axis=1))
    return np.mean(d[:,1::2])/np.mean(d[:,::2])


def check():
    rng=np.random.default_rng(204232)
    p=rng.uniform(-250.,250.,(8192,3))
    h,d=volume(p,.003)
    step=1.e-7
    numerical=np.column_stack([(volume(p+e*step,.003)[0]-volume(p-e*step,.003)[0])/(2.*step)
                               for e in np.eye(3)])
    err=np.linalg.norm(d-numerical,axis=1)
    print("field derivative median / p99 / max",np.percentile(err,[50,99,100]))
    assert np.quantile(err,.99)<1.e-5
    # One segment of the parabolic derivative of the smooth seam profile
    # for each authored width, with the original footprint attenuation.
    for width in (.026,.014,.021):
        pixel=.67*width
        q=rng.uniform(-.08,.08,4000)
        def line(r):
            return (1.-u(.16*width,width+.46*pixel,abs(r)))*(1.-u(.62,3.15,pixel/width))
        span=.84*width+.46*pixel
        t=np.clip((abs(q)-.16*width)/span,0.,1.)
        grad=-np.sign(q)*6.*t*(1.-t)/span*(1.-u(.62,3.15,pixel/width))
        assert abs(grad-(line(q+step)-line(q-step))/(2.*step)).max()<1.e-5
    y,x=np.mgrid[0:128,0:128]
    uv=np.column_stack((x.ravel(),y.ravel(),np.zeros(x.size)))
    for width in (.004,.008,.014,.024):
        p=uv*width+[47.427,8.203,11.352]
        h,d=volume(p,width)
        # Partial derivatives on a flat face. Gloss, seam profile, maps,
        # moss, albedo, AO and the final tangent normalization excluded.
        a=h.reshape(x.shape)
        paired=np.repeat((a[:,1::2]-a[:,::2]) / width,2,axis=1)
        actual=d[:,0].reshape(x.shape)
        shift=d[:,1].reshape(x.shape)
        # A separate scan, translated by one logical screen pixel, keeps
        # evaluations of the same locations identical for the analytic field.
        z,next_d=volume(p+[width,0.,0.],width)
        z=z.reshape(x.shape)
        moved=np.repeat((z[:,1::2]-z[:,::2])/width,2,axis=1)
        old=np.sqrt(np.mean((paired[:,1:]-moved[:,:-1])**2))
        new=np.sqrt(np.mean((actual[:,1:]-next_d[:,0].reshape(x.shape)[:,:-1])**2))
        print("m/px",width,"pair ratio dx/dy, shifted derivative RMS old/new",
              np.round([contrast(actual),contrast(shift.T),old,new],6))
        assert np.isfinite(paired).all() and np.all(np.diff(paired,axis=1)[:,::2]==0.)
        assert old>.001 and new<1.e-8
        assert .85<contrast(actual)<1.15 and .85<contrast(shift.T)<1.15


if __name__=="__main__":
    check()
