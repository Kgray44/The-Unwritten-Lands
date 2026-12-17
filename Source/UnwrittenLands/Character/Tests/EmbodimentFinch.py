"""Fit the crown and reveal the moving ends of the Lark cut at the nape.

This is an authoring transform in head-local centimetres, applied once.
The same two moving guide layers still drive the entire exported cut.
"""
from math import sin, sqrt

from EmbodimentTresses import _add, _cross, _dot, _unit


def _ease(t):
    t = min(1.,max(0.,t))
    return t*t*(3.-2.*t)


def _nape(point,loose):
    x,y,z = point
    if x>=-.4 or z>=3.8:
        return point
    # Leave the temple fit and the ear cover alone. Bring the low
    # curved edge up behind the trailing locks so the tips separate.
    blend = _ease((3.8-z)/12.)*_ease((-x-.4)/5.8)
    if loose:
        fall = _ease((3.8-z)/9.5)*_ease((-x-4.)/4.5)
        return (x-.12*fall,y,z-(1.78+.72*_ease((3.2-abs(y))/3.2))*fall)
    return (x-.26*blend,y,z+(2.65+.50*_ease((3.6-abs(y))/3.6))*blend)


def _fit(point,release,tip,loose):
    x,y,z = point
    if z<=4.8:
        return _nape(point,loose)
    dx,dz = x-.35,z-5.55
    # The upper skin vertices fit inside the 1.04 ellipsoid. Its
    # smallest principal radius bounds available clearance from below.
    h = sqrt((dx/10.3)**2+(y/7.9)**2+(dz/10.35)**2)
    room = (h-1.04)*7.9-.12
    # Reserve space for the free ends to lie down when soaked.
    lift = .31*tip*_ease((z-9.)/3.)*_ease((room+.56)/.55)*(1.-_ease((room-.32)/.72))
    if room<=0. and lift==0.:
        return point
    room = max(0.,room)
    # Follow the part over the top and behind each ear. Narrow channels
    # break up the highlight. Ease into the inset at the contact boundary.
    along = dx+.31*y+.65*sin(.53*dz+.39*y)
    rear = _ease((-dx-4.)/4.)
    grain = (1.-rear)*sin(3.35*along+.6*sin(1.67*along))+rear*sin(3.05*y+.58*dz)
    ease = _ease((z-4.8)/4.2)*(room/(.12+room))
    inset = (.665+.068*grain)*room/(1.+room/2.5)
    # At the roots use the exact same transformation for both layers.
    # Let the moving arches stand proud without floating at either end.
    inset = ease*(inset-release*(.33*inset+.105))
    return _add(point,_unit((dx,y,dz)),lift-inset)


def tailor(data):
    assert len(data["vertices"])==27293
    rest = data["vertices"][:]
    points,normals = data["vertices"],data["normals"]
    axes = ((.001,0.,0.),(0.,.001,0.),(0.,0.,.001))
    for i,(hair,_,loose,weight) in enumerate(data["colors"]):
        if hair!=1:
            continue
        p = points[i]
        release = loose*_ease((weight-.01)/.33)
        tip = loose*_ease((weight-.5)/.45)
        # The 96 Lark surface strokes are arches with both ends tucked
        # into the shell. Follow the shortened base at the neck. Only
        # the original free-ended locks extend past it.
        trailing = loose if i<22589 else 0.
        q = _fit(p,release,tip,trailing)
        if p is q:
            continue
        # Transform the authored normals by the cofactor of the local
        # derivative. Retain the smooth normals across UV seams.
        a,b,c = (_add(_fit(_add(p,e),release,tip,trailing),
                      _fit(_add(p,e,-1.),release,tip,trailing),-1.) for e in axes)
        u,v,w = _cross(b,c),_cross(c,a),_cross(a,b)
        x,y,z = normals[i]
        normals[i] = _unit(tuple(x*d+y*e+z*f for d,e,f in zip(u,v,w)))
        points[i] = q
    _limit_folds(data,rest)


def _limit_folds(data,rest):
    # A few very narrow triangles cross the grain. Bound changes to
    # their short altitude, spreading the correction between all three
    # corners. Move duplicates on both sides of a UV seam together.
    points = data["vertices"]
    groups = {}
    for i,p in enumerate(rest):
        if tuple(data["colors"][i][:3])==(1,0,0):
            groups.setdefault(tuple(p),[]).append(i)
    constraints = []
    for face in data["faces"]:
        if any(tuple(data["colors"][i][:3])!=(1,0,0) for i in face):
            continue
        a,b,c = face
        def edge(tri):
            v = _add(rest[tri[0]],rest[tri[1]],-1.)
            return _dot(v,v)
        a,b,c = max(((a,b,c),(b,c,a),(c,a,b)),key=edge)
        v = _add(rest[b],rest[a],-1.)
        u = _add(rest[c],rest[a],-1.)
        t = _dot(u,v)/_dot(v,v)
        height = _add(u,v,-t)
        length = sqrt(_dot(height,height))
        if length<.25*sqrt(_dot(v,v)):
            constraints.append((a,b,c,t,height,length))
    for _ in range(80):
        peak = 0.
        for a,b,c,t,h,length in constraints:
            line = _add(points[a],_add(points[b],points[a],-1.),t)
            error = _add(_add(points[c],line,-1.),h,-1.)
            change = sqrt(_dot(error,error))
            if change<=.49*length:
                continue
            peak = max(peak,change-.49*length)
            scale = (1.-.49*length/change)/(1.+t*t+(1.-t)**2)
            for i,w in ((a,1.-t),(b,t),(c,-1.)):
                p = _add(points[i],error,scale*w)
                for j in groups[tuple(rest[i])]:
                    points[j] = p
        if peak<.0005:
            return
    raise ValueError("Check hairline triangles before importing")
