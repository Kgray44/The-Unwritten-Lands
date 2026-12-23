"""Offline Scarp source validation. Pass the stdout of RibSite.cpp."""
from collections import Counter
from math import hypot, isfinite, radians, tan
from pathlib import Path
import sys
import time

root = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(root/"Tools"/"Landscape"), str(root/"Tools"/"Verdant"/"Terra")]
import Flora
import Parting
from Parting import add, sub, mul, cross, dot, unit


def eye(site, frame):
    t = 1.-abs(48-frame)/48.
    z0,z1,target = site.eyes
    p = (11.,152.-3.*t,z0+(z1-z0)*t)
    front = unit(sub((25.,0.,target),p))
    right = unit(cross((0.,0.,1.),front))
    return p, mul(front,640./tan(radians(41.5))), right, cross(front,right)


def hit(mesh, site, view, x,y):
    origin,front,right,up = view
    ray = unit(add(front,add(mul(right,x-640.),mul(up,360.-y))))
    best = 1.e6
    for a,u,v in mesh:
        h = cross(ray,v)
        det = dot(u,h)
        if abs(det)<1.e-12:
            continue
        s = sub(origin,a)
        r = dot(s,h)/det
        if not 0.<=r<=1.:
            continue
        q = cross(s,u)
        j = dot(ray,q)/det
        if j<0. or r+j>1.:
            continue
        d = dot(v,q)/det
        if .01 < d < best:
            best = d
    if best == 1.e6:
        return None
    p = add(origin,mul(ray,best))
    z,_ = site.ground(p)
    if p[2] < z:
        return None
    return best,p[2]-z


def surface(mesh, site):
    p = list(map(site.world,mesh.points))
    return [(p[i],sub(p[j],p[i]),sub(p[k],p[i])) for i,j,k in mesh.faces]


def verify(site, level, original):
    started = time.perf_counter()
    m = Parting.model(Flora,level,site)
    cost = (time.perf_counter()-started)*1000.
    assert vars(m) == vars(Parting.model(Flora,level,site))
    assert len(m.faces)==(1160,884)[level]
    # Exact original lower rings and UV0 remain, including the hidden poles.
    for k in range(6):
        start = k*46
        offset = m.points.index(original.points[start])
        assert m.points[offset:offset+34]==original.points[start:start+34]
        assert m.uv[offset:offset+46]==original.uv[start:start+46]
        for i in range(34,46):
            p,q = original.points[start+i],m.points[offset+i]
            assert p[:2]==q[:2] and p[2]>=q[2]
    pos = list(map(site.world,m.points))
    floor = list(map(site.ground,pos))
    lifts = [p[2]-f[0] for p,f in zip(pos,floor)]
    normals = list(map(site.world_normal,m.normals))
    gap = min(site.reach-hypot(*sub(p,site.anchor)[:2]) for p in pos)
    assert gap>0. and max(lifts)<.18
    for p,n,c,uv in zip(m.points,m.normals,m.colors,m.uv):
        assert all(map(isfinite,(*p,*n,*c,*uv)))
        assert abs(hypot(*n)-1.)<1.e-7 and all(0.<=v<=1. for v in c)
    edges = Counter()
    contacts = 0
    min_area,min_dot = 1.e6,1.
    for f in m.faces:
        a,b,c = (m.points[i] for i in f)
        face = cross(sub(c,a),sub(b,a))
        min_area = min(min_area,hypot(*face)*.5)
        u,v,w = (m.uv[i] for i in f)
        assert abs((v[0]-u[0])*(w[1]-u[1])-(v[1]-u[1])*(w[0]-u[0]))>1.e-8
        keys = [tuple(round(v,6) for v in p) for p in (a,b,c)]
        for i in range(3):
            edges[keys[i-1],keys[i]] += 1
        if min(lifts[i] for i in f)>0.:
            min_dot = min(min_dot,*(dot(unit(face),m.normals[i]) for i in f))
        # Include edge midpoints and centre on the actual Island split.
        h = [lifts[i] for i in f]
        for a,b,c in ((.5,.5,0.),(.5,0.,.5),(0.,.5,.5),(1/3,1/3,1/3)):
            p = add(mul(pos[f[0]],a),add(mul(pos[f[1]],b),mul(pos[f[2]],c)))
            h.append(p[2]-site.ground(p)[0])
        if min(h)<=0.<=max(h):
            contacts += 1
            for i in f:
                assert m.colors[i][3]==0. and dot(normals[i],floor[i][1])>1.-1.e-9
    assert min_area>.08 and min_dot>.35 and contacts
    assert all(a!=b and count==edges[b,a]==1 for (a,b),count in edges.items())
    print(f"LOD{level} source {len(pos)} verts {len(m.faces)} faces {contacts} contact "
          f"min_area_cm2={min_area:.4f} min_dot={min_dot:.3f} gap_m={gap:.4f} "
          f"peak_m={max(lifts):.4f} author_ms={cost:.2f}")
    return surface(m,site)


def check(path):
    if not __debug__:
        raise RuntimeError("Run with assertions")
    site = Parting.Exposure(path)
    original = [Flora.model("Scarp",i) for i in range(2)]
    stock = [surface(m,site) for m in original]
    trial = [verify(site,i,original[0]) for i in range(2)]
    rays = {0:((744,531),(721,544),(680,665)),48:((1130,620),(1080,501),(904,612),(812,699))}
    diffs = [[],[]]
    for frame,probes in rays.items():
        view = eye(site,frame)
        for x,y in probes:
            for j,pair in enumerate((stock,trial)):
                a,b = (hit(mesh,site,view,x,y) for mesh in pair)
                assert a and b and 0.<a[1]<.19 and 0.<b[1]<.19
                diffs[j].append(abs(a[0]-b[0])*1000.)
    for label,data in zip(("stock","trial"),diffs):
        print(label,"seven V01 rays, absolute LOD depth delta mm",*(round(x,2) for x in data))
    assert max(diffs[1])<max(diffs[0]) and sum(diffs[1])<sum(diffs[0])
    print("PASS original basal rings, manifold, contact, masks and seven V01 rays")


if __name__=="__main__":
    check(sys.argv[1])
