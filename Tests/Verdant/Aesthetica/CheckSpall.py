"""Read CoveScarps.cpp stdout. Geometry and projection checks only, no rendering."""
from collections import Counter
from itertools import combinations
from pathlib import Path
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))
from Tools.Landscape import Flora
from Tools.Verdant.Aesthetica import Spall

# Approximate route eyes in metres. 109-WoodlandBaseA 00011 and 00012.
EYES = ((43.626,0.,6.63),(47.867,0.,6.25))
LATTICE = {(x,y) for x in range(92,109,4) for y in (16,20)} | {(104,24),(108,24)}


def unit(a):
    return a / np.linalg.norm(a,axis=-1,keepdims=True)


def basis(site):
    x,y,z,a,b,w,h = site
    up = unit(np.array([-a,-b,1.]))
    axis = unit(np.array([b,-a,0.]))
    frame = np.array([w*axis,h*np.cross(up,axis),.9*up])
    return np.array([x,y,z])-.012*up, frame, up


def topology(m, level, chips=Spall.CHIPS):
    points, faces = np.array(m.points), np.array(m.faces)
    assert len(faces) < (480,336)[level]
    assert (points.min(0) >= (-118.24,-87.74,-22.7)).all()
    assert (points.max(0) <= (114.14,86.15,12.68)).all()
    assert np.isfinite(m.colors).all() and not np.any(np.array(m.colors)[:,3])
    assert np.allclose(np.linalg.norm(m.normals,axis=1),1.)
    edges = Counter((a,b) for f in m.faces for a,b in zip(f,f[1:]+f[:1]))
    assert all(n==1 and edges[b,a]==1 for (a,b),n in edges.items())
    assert len(points)-len(edges)//2+len(faces) == 2*len(chips)
    # Every cross section is a radial contraction within its own outline.
    # Strict angular order and a separating axis exclude overlapping shards.
    for (x,y),_,shape in chips:
        v = np.array(shape)[:,:2] - [x,y]
        angle = np.unwrap(np.arctan2(v[:,1],v[:,0]))
        sweep = np.diff(np.r_[angle,angle[0]+2*np.pi])
        assert (sweep>0).all() and (sweep<np.pi).all()
    for a,b in combinations(chips,2):
        angle = np.arange(180)*np.pi/180.
        axes = np.array([np.cos(angle),np.sin(angle)])
        p,q = (np.array(t[2])[:,:2]@axes for t in (a,b))
        assert np.maximum(p.min(0)-q.max(0),q.min(0)-p.max(0)).max()>6.
    a,b,c = points[faces].transpose(1,0,2)
    n = np.cross(c-a,b-a)
    assert np.all(np.where(np.max(points[faces,2],axis=1)<0,n[:,2]<0,n[:,2]>0))
    uv = np.array(m.uv)[faces]
    assert np.abs(np.linalg.det(uv[:,1:]-uv[:,:1])).min()>1.e-6
    return points,faces


def clip(poly, signed):
    result = []
    for a,b in zip(poly,poly[1:]+poly[:1]):
        u,v = signed(a),signed(b)
        if u>=0:
            result.append(a)
        if (u<0) != (v<0):
            result.append(a+(b-a)*(u/(u-v)))
    return result


def contact(m, site, grid, lattice=LATTICE):
    # Signed distances are affine on both sides of every floor diagonal.
    # Check all intersection corners, including ones between mesh vertices.
    origin, frame, up = basis(site)
    p = origin+np.array(m.points)@frame*.01
    buried, high, shared = [], [], []
    for tri in m.faces:
        poly = list(p[list(tri)])
        lo,hi = np.floor(np.array([np.min(poly,0),np.max(poly,0)])/4.).astype(int)*4
        gaps = []
        for i in range(lo[0],hi[0]+1,4):
            for j in range(lo[1],hi[1]+1,4):
                cell = clip(clip(poly,lambda v:v[0]-i),lambda v:i+4-v[0])
                cell = clip(clip(cell,lambda v:v[1]-j),lambda v:j+4-v[1])
                for sign in (1,-1):
                    part = clip(cell,lambda v:sign*(4+i+j-v[0]-v[1]))
                    if not part:
                        continue
                    x,y = (i,j) if sign==1 else (i+4,j+4)
                    keys = {(x,y),(i+4,j),(i,j+4)}
                    assert keys<=lattice
                    h = grid[x,y]
                    dx,dy = (grid[i+4,j]-h)*sign*.25,(grid[i,j+4]-h)*sign*.25
                    if sign<0:
                        dx,dy = dy,dx
                    for u,v,z in part:
                        delta = z-h-dx*(u-x)-dy*(v-y)
                        gaps.append(100*delta/np.sqrt(1+dx*dx+dy*dy))
        if max(m.points[t][2] for t in tri)<0.:
            buried.append(-max(gaps))
        if min(gaps)<=0<=max(gaps):
            assert all(m.normals[t]==Flora.UP for t in tri)
            shared.append(tuple(m.points[t] for t in tri))
        high.append(max(gaps))
    assert min(buried)>=6. and 2.<max(high)<=10.22 and shared
    assert np.linalg.norm(p[:,:2]-site[:2],axis=1).max() < np.hypot(1.61*site[5],.96*site[6])+.17
    return min(buried),max(high),shared,(p.min(0),p.max(0))


def projection(m, site, grid, eyes=EYES):
    # Uniform subtriangle centroids. Integrate front-facing projected area
    # before self-occlusion. A risk estimate for high-contrast edge lighting.
    origin,frame,up = basis(site)
    tris = np.array(m.faces)
    points = origin+np.array(m.points)@frame*.01
    a,b,c = points[tris].transpose(1,0,2)
    area = np.cross(c-a,b-a)*.5
    normals = unit(np.array(m.normals)@np.linalg.inv(frame).T)
    weights = []
    for i in range(6):
        for j in range(6-i):
            for d in ((1/3,2/3) if i+j<5 else (1/3,)):
                u,v = (i+d)/6,(j+d)/6
                weights.append((u,v,1-u-v))
    p = np.array(weights)@points[tris]
    n = unit(np.array(weights)@normals[tris])
    x,y,z = p.transpose(2,0,1)
    i,j = (np.floor(v/4).astype(int)*4 for v in (x,y))
    u,v = (x-i)*.25,(y-j)*.25
    far = (u+v>1)*4
    get = np.vectorize(lambda a,b:grid[a,b])
    bed = get(i+far,j+far)*np.abs(1-u-v)+get(i+4,j)*np.minimum(u,1-v)+get(i,j+4)*np.minimum(v,1-u)
    visible = z>bed
    result = []
    for eye in eyes:
        view = np.array(eye)-p
        pixels = np.maximum(0.,(view*area[:,None,:]).sum(2)) * (640.**2/(-view[:,:,0])**3)/len(weights)
        result.append([pixels[visible].sum(),pixels[visible & (n@up<np.cos(np.pi/6))].sum()])
    return np.array(result)


def check(path):
    sites,grid = {},{}
    for row in Path(path).read_text(encoding="utf-8-sig").splitlines():
        kind,x,y,*fields = row.split()
        key = (int(x),int(y))
        if kind=="cell":
            sites[key] = np.array(fields,float)
        else:
            assert kind=="node"
            grid[key] = float(fields[0])
    assert set(sites)=={(26,5),(28,5),(29,5),(29,4)}
    near = {}
    coverage = {}
    for level in (0,1):
        m,stock = Spall.model(Flora,level),Flora.model("Scarp",level)
        p,f = topology(m,level)
        rows,boxes = [],[]
        for key,site in sites.items():
            low,high,rim,box = contact(m,site,grid)
            if level==0:
                near[key] = rim
            assert near[key]==rim
            boxes.append(box)
            rows.append((low,high))
        for (a,b),(c,d) in combinations(boxes,2):
            assert np.any((b<c)|(d<a))
        print("LOD",level,"vertices",len(p),"triangles",len(f),"min burial, max relief cm",
              np.round([min(r[0] for r in rows),max(r[1] for r in rows)],3))
        projected = {}
        for name,mesh in (("stock",stock),("spall",m)):
            projected[name] = {k:projection(mesh,s,grid) for k,s in sites.items()}
            totals = sum(projected[name].values())
            print(name,"projected, >30 degree normal tilt px^2 (11,12)",totals.round(2).tolist())
        for key,result in projected["spall"].items():
            assert np.all(result[:,1] < projected["stock"][key][:,1]), key
            area = result[:,0]
            if level==0:
                coverage[key] = area
            assert np.all(area>0.) and np.allclose(area,coverage[key],rtol=.01)


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    check(sys.argv[1])
