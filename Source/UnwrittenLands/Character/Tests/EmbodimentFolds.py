"""Proper self-crossings on the free part of the submitted Unreal cape.

Run in the unattended fitting or directly with Python for the fixtures.
This excludes faces sharing an edge, coplanar contact and the decorative capelet.
"""
import math


# ExplorerWardrobe::Quad emits A,C,B then B,C,D.
INDICES = [j*21+i+d for j in range(20) for i in range(20) for d in (0,21,1,1,21,22)]
FACES = [tuple(INDICES[k:k+3]) for k in range(0,len(INDICES),3)]


def sub(a,b):
    return a[0]-b[0],a[1]-b[1],a[2]-b[2]


def cross(a,b):
    x,y,z = a
    u,v,w = b
    return y*w-z*v,z*u-x*w,x*v-y*u


def dot(a,b):
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]


def cuts(p,q,tri):
    a,b,c = tri
    d = sub(q,p)
    e,f = sub(b,a),sub(c,a)
    h = cross(d,f)
    det = dot(e,h)
    if abs(det)<1.e-9:
        return False
    s = sub(p,a)
    u = dot(s,h)/det
    if u<0. or u>1.:
        return False
    k = cross(s,e)
    v = dot(d,k)/det
    return 0.<=v<=1.-u and 1.e-6<dot(f,k)/det<1.-1.e-6


def intersects(a,b):
    return any(cuts(p[i-1],p[i],q) for p,q in ((a,b),(b,a)) for i in range(3))


def survey(points,indices):
    if len(points)!=441 or list(indices)!=INDICES:
        raise ValueError("Unexpected submitted sheet topology")
    if any(not math.isfinite(x) for p in points for x in p):
        raise ValueError("Nonfinite cloth")
    # Sweep rectangles from the collar down. Do not discard pairs just
    # because they were in the same row or column before the gust.
    boxes = []
    area2 = math.inf
    for i,face in enumerate(FACES):
        a,b,c = tri = tuple(points[k] for k in face)
        n = cross(sub(b,a),sub(c,a))
        area2 = min(area2,dot(n,n))
        x,y,z = zip(*tri)
        boxes.append((-max(z),-min(z),min(y),max(y),min(x),max(x),i,tri))
    if area2<1.e-16:
        return [],0.
    active = []
    collisions = []
    for box in sorted(boxes):
        high,_,left,right,near,far,i,tri = box
        active = [item for item in active if item[1]>=high]
        for _,_,l,r,f,g,j,other in active:
            if r<left or l>right or g<near or f>far:
                continue
            a,b,c = FACES[i]
            shared = (a in FACES[j])+(b in FACES[j])+(c in FACES[j])
            if shared==1:
                # A vertex alone need not prevent a more distant crossing.
                # A shared endpoint cannot be an interior hit on the
                # incident edge. Only test the two opposite edges.
                def opposite(face,adjacent):
                    return tuple(points[k] for k in face if k not in adjacent)
                if not (cuts(*opposite(FACES[i],FACES[j]),other) or
                        cuts(*opposite(FACES[j],FACES[i]),tri)):
                    continue
                collisions.append((j,i))
            elif not shared and intersects(tri,other):
                collisions.append((j,i))
        active.append(box)
    return collisions,.5*math.sqrt(area2)


if __name__=="__main__":
    # An accordion moving in depth can bend without contacting itself.
    sheet = [(4.*math.sin(.8*j+.2*i),i*3.,-j*3.) for j in range(21) for i in range(21)]
    for trial in (sheet,[(0.,y,z) for x,y,z in sheet]):
        collisions,area = survey(trial,INDICES)
        assert not collisions and area>=4.5
    # A loop crossing itself, with a transverse cut between distant rows.
    loop = [(9.*math.sin(t),3.*i,13.*math.sin(2.*t))
            for t in [.4*j-3.75 for j in range(21)] for i in range(21)]
    collisions,area = survey(loop,INDICES)
    assert area>.01 and collisions and any(abs(i//40-j//40)>5 for i,j in collisions)
    assert not survey([(0.,0.,0.)]*441,INDICES)[1]
    assert intersects(((0.,0.,0.),(2.,0.,0.),(0.,2.,0.)),
                      ((0.,0.,0.),(.4,.4,2.),(.4,.4,-1.)))
    for positions,indices in ((sheet,INDICES[:-3]),(sheet[:-1],INDICES),([(math.nan,0,0)]+sheet[1:],INDICES)):
        try:
            survey(positions,indices)
        except ValueError:
            continue
        raise AssertionError("Malformed input accepted")
    print("EMBODY_FOLDS PASS flat, ripples, crossing loop, degenerate faces, invalid inputs")
