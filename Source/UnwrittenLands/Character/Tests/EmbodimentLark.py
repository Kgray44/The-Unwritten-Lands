"""Surface-combed upper layers on the existing Wren haircut.

Each arc is a stroke on the outer envelope in cm. Top strokes use x,y,
front and rear strokes use y,z and both sides use z,x. The original geometry under the parted hair stays
intact. This also leaves the fitted lower strands and jaw contacts alone.
"""
from math import cos, floor, pi, sin
from random import Random

from EmbodimentTresses import PATCHES, _add, _frames, _sample, _unit, append_wren


# Start close to the part and sweep with the grain. The ends dip into
# the next group. Keep a few fine broken hairs over the highest ridge.
TOP = (
    ((.1,-3.3),(-1.2,-1.5),(-2.6,1.1),(-4.2,3.4),(-6.8,5.4)),
    ((-1.1,-3.),(-2.3,-1.),(-4.,1.2),(-6.4,2.8),(-9.4,3.)),
    ((1.,-2.7),(-.5,-1.),(-1.3,1.8),(-3.1,4.8),(-4.8,7.4)),
    ((2.,-2.6),(.9,-1.2),(-.1,1.2),(-.5,4.),(-1.8,7.8)),
    ((2.3,-2.7),(2.,-.7),(1.6,2.1),(1.9,4.4),(1.,7.5)),
    ((3.,-2.5),(3.8,-.4),(4.3,1.8),(4.5,4.6),(3.9,7.8)),
    ((4.1,-2.9),(5.4,-1.3),(6.2,1.1),(6.1,4.3),(6.8,7.4)),
    ((5.5,-3.4),(6.8,-1.2),(7.6,.7),(7.9,3.3),(7.4,6.2)),
    ((1.4,-.4),(.8,-2.4),(-1.3,-4.5),(-2.9,-5.8),(-5.5,-7.1)),
    ((3.8,-.5),(2.8,-2.7),(2.1,-4.1),(.5,-5.8),(-1.4,-7.4)),
    ((5.6,-2.1),(4.8,-3.7),(4.4,-5.4),(3.,-6.1),(1.7,-7.8)),
)
FRINGE = (
    ((-4.,12.3),(-1.2,12.),(1.4,11.8),(3.2,11.3),(6.3,10.1)),
    ((-4.3,11.6),(-2.,11.),(.8,10.9),(3.2,10.5),(6.1,9.4)),
    ((-4.4,10.8),(-1.7,10.4),(.5,10.2),(3.,9.9),(5.9,9.4)),
    ((-3.8,10.2),(-1.4,9.98),(.7,9.74),(3.1,9.44),(5.7,9.6)),
)


# Side views use (height, forward distance), following the lay of the
# hair behind each ear. The left side has a shorter, more swept-back part.
FALL = (
    ((13.,2.4),(10.,3.6),(6.,4.3),(3.,3.6),(.4,3.9)),
    ((14.,.4),(11.,1.6),(7.5,2.9),(3.,2.1),(-1.,2.3)),
    ((13.,-.8),(10.,-.1),(6.,1.),(2.9,.5),(-1.7,1.1)),
    ((13.7,-1.5),(10.,-2.1),(6.,-1.8),(2.,-1.1),(-1.4,-1.5)),
    ((12.1,-3.2),(9.,-4.4),(6.,-4.),(3.1,-3.),(-1.,-2.3)),
    ((11.,-4.5),(9.,-5.8),(6.,-5.6),(3.,-4.2),(-1.5,-3.6)),
)
TUCK = (
    ((12.,3.5),(9.,3.9),(6.,3.5),(2.4,2.2),(-1.6,1.8)),
    ((12.8,2.1),(10.,2.6),(7.,1.3),(3.,.2),(-.7,1.)),
    ((12.8,1.3),(9.,.1),(6.,-1.),(3.,-1.4),(-1.8,-.2)),
    ((13.,-.7),(9.,-2.5),(6.,-3.),(2.8,-2.6),(-1.3,-1.5)),
    ((12.9,-2.),(10.,-3.5),(7.,-4.8),(3.4,-3.9),(-.3,-3.4)),
    ((12.1,-3.2),(9.,-5.9),(6.,-6.2),(3.,-5.),(-.5,-4.3)),
)
# The nape sweeps in behind both side sections, in rear (y,z) view.
BACK = (
    ((-4.,11.),(-5.7,9.),(-6.1,6.),(-5.4,3.),(-4.3,.4)),
    ((-1.8,12.9),(-3.8,9.),(-4.,6.),(-3.5,3.),(-1.7,-1.)),
    ((-.9,13.),(-1.3,9.),(-1.,6.),(-.2,3.),(-.6,-1.4)),
    ((1.1,13.),(.7,10.),(2.,7.),(2.8,4.),(1.4,-.6)),
    ((1.7,12.),(3.4,9.),(4.3,6.),(5.5,3.),(4.6,.2)),
)


def envelope(data,axis,sign=1):
    """Project exactly onto the outermost base triangle at this location."""
    cells = {}
    a,b = (axis+1)%3,(axis+2)%3
    points,colors = data["vertices"],data["colors"]
    for tri in data["faces"]:
        if any(colors[i][0]!=1 or colors[i][2] for i in tri):
            continue
        p,q,r = (points[i] for i in tri)
        if max(sign*p[axis],sign*q[axis],sign*r[axis])<4.:
            continue
        dx,dy = q[a]-p[a],q[b]-p[b]
        sx,sy = r[a]-p[a],r[b]-p[b]
        det = dx*sy-dy*sx
        if abs(det)<1.e-8:
            continue
        info = (p[a],p[b],p[axis],sy/det,-sx/det,-dy/det,dx/det,q[axis]-p[axis],r[axis]-p[axis])
        for i in range(floor(min(p[a],q[a],r[a])),1+floor(max(p[a],q[a],r[a]))):
            for j in range(floor(min(p[b],q[b],r[b])),1+floor(max(p[b],q[b],r[b]))):
                cells.setdefault((i,j),[]).append(info)

    def project(x,y):
        peak = None
        for px,py,z,ux,uy,vx,vy,s,t in cells.get((floor(x),floor(y)),()):
            u = (x-px)*ux+(y-py)*uy
            v = (x-px)*vx+(y-py)*vy
            if min(u,v,1.-u-v)>=-1.e-6:
                hit = sign*(z+u*s+v*t)
                if peak is None or hit>peak:
                    peak = hit
        if peak is None or peak<5.:
            raise ValueError(f"Stroke left the upper Wren shell at {axis}, {x:.2f}, {y:.2f}")
        return sign*peak
    return project


def append_lark(data):
    append_wren(data)
    rng = Random(35729)
    for strokes,axis,sign in ((TOP,2,1),(FRINGE,0,1),(FALL,1,1),(TUCK,1,-1),(BACK,0,-1)):
        project = envelope(data,axis,sign)
        for stroke in strokes:
            for child in range(3):
                count = 20
                width = (.27,.115,.065)[child]*rng.uniform(.80,1.2)
                rise = (.14,.26,.39)[child]*rng.uniform(.78,1.12)
                columns = 3 if child==0 else 2
                phase = rng.uniform(0.,2.*pi)
                path,heights = [],[]
                for j in range(count+1):
                    t = j/count
                    x,y = _sample(stroke,t*(1.-.055*child))
                    cross = (.09+.045*child)*sin(phase+5.*t)+(.18*child-.12)*sin(pi*t)
                    if axis==2:
                        x += cross
                    elif strokes is FRINGE:
                        y += cross*.68+.50
                    elif axis==1:
                        y += cross
                    else:
                        x += cross
                    heights.append(project(x,y))
                    path.append((x,y))
                # Follow the curved surface without reproducing every tiny
                # step between adjacent strips in the original cap.
                points = []
                for j,(x,y) in enumerate(path):
                    t = j/count
                    h = (.25*heights[max(0,j-1)]+.5*heights[j]+.25*heights[min(count,j+1)])
                    wave = sin(pi*t)
                    h += sign*((rise+.055*cos(phase+8.*t))*wave-.29*(1.-wave)**3)
                    points.append(((h,x,y),(y,h,x),(x,y,h))[axis])
                left,right,base,tip = rng.choice(PATCHES)
                u = rng.uniform(left+5.,right-5.)
                for j,(across,normal) in enumerate(_frames(points)):
                    t = j/count
                    radius = .5*width*(.70+.30*sin(pi*t))*(1.-.89*t**3)
                    for i in range(columns):
                        s = 2.*i/(columns-1)-1.
                        k = len(data["vertices"])
                        p = _add(_add(points[j],across,radius*s),normal,.24*radius*(1.-s*s))
                        data["vertices"].append(p)
                        data["normals"].append(_unit(_add(normal,across,.45*s)))
                        # Leave the underlayer smoothly, follow the actual
                        # outer guide, then rejoin the neighboring lock.
                        data["colors"].append((1,0,1,(.26+.085*child)*sin(pi*t)**1.3))
                        data["uv"].append(((u+max(.85,22*radius)*s)/2048.,
                                           (1024.+base+(tip-base)*t)/2048.))
                        if i and j:
                            data["faces"].extend(((k-columns-1,k-1,k-columns),(k-columns,k-1,k)))
