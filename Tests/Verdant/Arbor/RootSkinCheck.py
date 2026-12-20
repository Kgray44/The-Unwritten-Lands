"""Verify 7901 identity, custody of the unaffected parts and post-pack UV signs."""
from math import isfinite
from struct import pack,unpack
from hashlib import sha256
import RootSkin as R


def packed(uv):
    return unpack('<ee',pack('<ee',*uv))


def det(uv,face):
    (x,y),(u,v),(s,t)=(uv[i] for i in face)
    return (u-x)*(t-y)-(v-y)*(s-x)


def physical(m):
    h=sha256()
    for p,n,c in zip(m.points,m.normals,m.colors,strict=True):
        h.update(pack('<7f',*p,*n,c[3]))
    for f in m.faces:
        h.update(pack('<3I',*f))
    return h.hexdigest()


def check(l):
    original=R.ArchFit.model(R.HOST,l)
    skin=R.model(R.HOST,l)
    assert (original.points,original.faces,original.normals)==(skin.points,skin.faces,skin.normals)
    assert physical(original)==physical(skin)
    assert len(original.faces)==R.COUNTS[l]
    n=(12,8,6,5)[l]+1
    changed=set()
    for i,(p,b,a,u,v) in enumerate(zip(original.points,original.colors,skin.colors,original.uv,skin.uv,strict=True)):
        assert a[3]==b[3]==0. and all(isfinite(x) for x in (*v,*a))
        assert all(0.<=x<=1. for x in a) and (u[0]<1.5)==(packed(v)[0]<1.5)
        if a==b and u==v:continue
        assert p[2]>31. and p[0]<65. and v[0]<1.5
        ring=i//n
        assert 2<=ring<=6 or (18<=ring<67 and (ring-18)%7<=2)
        changed.add(i)
    assert changed and set(range(4*n,5*n))<=changed
    for r in range(67):
        first,last=r*n,r*n+n-1
        a,b=skin.uv[first],skin.uv[last]
        assert abs(a[0]+1.-b[0])<1.e-8 and abs(a[1]-b[1])<1.e-8
        assert max(abs(x-y) for x,y in zip(skin.colors[first],skin.colors[last]))<1.e-8
    a,b=([packed(uv) for uv in m.uv] for m in (original,skin))
    ratios=[det(b,f)/det(a,f) for f in skin.faces if changed.intersection(f)]
    assert .25<min(ratios)<=max(ratios)<1.85
    assert R.ArchFit.fit.signature(skin)==R.SIG[l]
    print(l,len(skin.points),len(skin.faces),len(changed),len(ratios),
          round(min(ratios),5),round(max(ratios),5),physical(skin))


if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    for i in range(4):check(i)
    for name,l in (('Overturn',0),('Den',1),('Hollow',2),('Undercut',4),('Undercut',True)):
        try:R.model(name,l)
        except ValueError:continue
        raise AssertionError((name,l))
