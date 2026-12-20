"""Independent geometry check for the opt-in pine squirrel coat.

Read the real section profile from the private header. Exercise a separate
scalar reference for its animation and triangle winding. This is neither UE
execution nor proof of clearance on a particular curved tree.
"""
from math import sin, cos, pi, sqrt, dist, hypot
from pathlib import Path
import re


def previous(effort,rest,look,beat,time):
    stride=sin(beat)*effort
    trail=effort*(4+stride)
    old=[(-10.8,0,1.9)]
    for i in range(1,13):
        u=i/12
        old.append((-10.8-11.6*sin(u*pi)+u*(6.4-trail*2.65),
                    u*(2.8*look+1.66*sin(3.5*time+2.62*u)+1.52*stride),
                    1.9+u*(17.6+3*rest-trail)-3.1*sin(u*2*pi)))
    return sum(dist(a,b) for a,b in zip(old,old[1:]))


def add(a,b): return tuple(x+y for x,y in zip(a,b))
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def mul(a,k): return tuple(x*k for x in a)
def dot(a,b): return sum(x*y for x,y in zip(a,b))
def unit(a): return mul(a,1/hypot(*a))
def cross(a,b):
    x,y,z=a
    p,q,r=b
    return y*r-z*q,z*p-x*r,x*q-y*p


def model(profile,step,effort,rest,look,beat,time):
    points=[(-10.8,0,1.9)]
    swing=sin(beat)*effort
    curl=(1-effort)*rest
    for i in range(12):
        u=(i+.5)/12
        pitch=.29-.23*effort+.06*curl+u*(2.50+.32*curl-1.76*effort)
        pitch+=.09*swing+.10*u*effort*sin(beat-2.1*u)
        y=.16*look*u+.085*u*sin(3.5*time-2.62*u)-.115*swing
        plane=sqrt(1-y*y)
        d=(-cos(pitch)*plane,y,sin(pitch)*plane)
        points.append(add(points[-1],mul(d,step)))
    rings=[]
    for i,(w,h) in enumerate(profile):
        along=unit(sub(points[min(i+1,12)],points[max(i-1,0)]))
        across=unit(cross(along,(0,1,0)))
        right=cross(across,along)
        ring=[add(points[i],add(mul(right,w*cos(j*pi/6)),mul(across,h*sin(j*pi/6)))) for j in range(12)]
        rings.append(ring)
    vertices=[p for ring in rings for p in ring]+[points[0],points[-1]]
    normals=[]
    for i,ring in enumerate(rings):
        for j in range(12):
            along=sub(rings[min(12,i+1)][j],rings[max(0,i-1)][j])
            normals.append(unit(cross(sub(ring[(j+1)%12],ring[j-1]),along)))
    normals.extend([unit(sub(points[0],points[1])),unit(sub(points[-1],points[-2]))])
    faces=[]
    for i in range(13):
        for j in range(12):
            k,l=i*12+j,i*12+(j+1)%12
            if not i:
                faces.extend([(156,k,l),(157,l+144,k+144)])
                continue
            faces.extend([(k-12,k,l),(k-12,l,l-12)])
            for a,b,c in faces[-2:]:
                normal=cross(sub(vertices[c],vertices[a]),sub(vertices[b],vertices[a]))
                assert dot(normal,sub(vertices[a],points[i-1]))>0
    for i in range(2,12):
        for j in range(i%2,12,2):
            root,end=rings[i][j],rings[i+1][j]
            width=unit(sub(rings[i][(j+1)%12],rings[i][j-1]))
            outward=unit(sub(root,points[i]))
            base=sub(root,mul(outward,.12))
            reach=.38+.075*((i*7+j*3)%5)
            tip=add(end,add(mul(unit(sub(end,points[i+1])),reach),
                            mul(sub(points[i+1],points[i]),.82 if i==11 else .22)))
            assert dot(cross(width,sub(tip,base)),outward)>0
            normals.extend([unit(cross(width,sub(tip,base)))]*3)
            k=len(vertices)
            vertices.extend([sub(base,mul(width,.46)),tip,add(base,mul(width,.46))])
            faces.append((k,k+1,k+2))
    assert len(vertices)==338 and len(faces)==372
    for a,b,c in faces:
        face=cross(sub(vertices[c],vertices[a]),sub(vertices[b],vertices[a]))
        assert hypot(*face)>.001 and dot(face,normals[a])>0
    length=sum(dist(a,b) for a,b in zip(points,points[1:]))
    assert max(abs(dist(a,b)-step) for a,b in zip(points,points[1:]))<1e-10
    # Minimum signed distance from the ideal local bark tangent, cm.
    margin=min(v[2] for v in vertices)+6.4+.58*swing-.65*rest
    assert margin>0
    return length,margin,max(v[2] for v in vertices),points[-1]


def check(header):
    if not __debug__:
        raise RuntimeError('Enable validation')
    profile=[tuple(map(float,row)) for row in re.findall(r'\{([\d.]+),([\d.]+)\}',header)]
    step=float(re.search(r'double Step=([\d.]+);',header)[1])
    assert len(profile)==13 and 9.2<=step*12<=15.8
    trials=[(e,r,x,i*pi/4,t) for e,r in [(0,1),(0,0),(.5,0),(1,0)]
            for x in (-1,0,1) for i in range(8) for t in (0,.4,1.2)]
    results=[model(profile,step,*row) for row in trials]
    lengths=[previous(*row) for row in trials]
    print('poses',len(results),'prior_cm',min(lengths),max(lengths),'chain_cm',step*12,
          'max_error_cm',max(abs(length-step*12) for length,_,_,_ in results),
          'minimum_tangent_cm',min(m for _,m,_,_ in results))
    for label,e,r in [('rest',0,1),('watch',0,0),('run',1,0)]:
        length,margin,height,tip=model(profile,step,e,r,0,0,0)
        print(label,'tip_cm',tip,'height_cm',height)
    # Ideal projected width in a pinhole example. Range to pawn is a proxy.
    for metres in (5.588,7.343,7.773,9.893):
        print(metres,'m at 1280 wide, 90 degrees HFOV, widest section px',
              round(640*max(w for w,h in profile)*2/(metres*100),2))


if __name__=='__main__':
    path=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/Wildlife/WildBrush.h'
    check(path.read_text())
