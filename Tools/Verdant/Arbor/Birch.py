"""A3 paper birch. Seeded long shoots, alternate leaves and persistent short shoots.

Static authoring in centimetres. A new form requires a new identity and a
measured profile. No per-site generation, view query or world random stream.
"""
from dataclasses import dataclass
from math import cos, sin, tau, pi, dist
from random import Random

from Spruce import (Mesh, ROOT, PADDING, ZERO, UP, along, at, add, unit, mul,
                    mix, cross, tube)
from Maple import spray

SIZES = [1., .52, .18, .060]
BARK = (.51, .465, .392)
YOUNG = (.218, .104, .063)
TWIG = (.089, .047, .026)
CATKIN = (.229, .119, .033)
LEAF = (.115, .214, .037)


@dataclass(frozen=True)
class Birch:
    seed: int
    stage: str
    height: float
    radius: float
    compliance: float
    lock: float
    # Height fraction, crown start, reach, stem lean, heading, branch count
    stems: tuple


HABITS = {
    "Switch": Birch(91763, "sapling", 272., 2.8, .98, 24.,
                    ((1., 66., 48., 23., .56, 12),)),
    "Lantern": Birch(61825, "mature", 1378., 16., .74, 435.,
                     ((1., 334., 203., 49., .43, 27),)),
    "Coppice": Birch(29318, "young-adult", 842., 13., .84, 118.,
                     ((1., 239., 168., 134., 1.82, 13),
                      (.83, 191., 152., 211., 4.24, 10),
                      (.69, 185., 117., 175., .35, 9)))
}


def stem(h,index):
    f,_,_,lean,a,_ = h.stems[index]
    high = f*h.height
    foot = h.radius
    lock = h.lock if len(h.stems)==1 else 0.
    offset = (4.,-2.,0.) if lock==435. else ZERO
    # Branch anchors are sampled on these same straight segments in every tier.
    heights = sorted({-foot*3.,0.,foot*.91,foot*2.67,lock,
                      .49*high,.68*high,.83*high,high})
    for z in heights:
        t = max(z,0.)/high
        u = max(z-lock,0.)/(high-lock)
        r = h.radius*(1. if index==0 else .82 if index==1 else .66)
        multi = len(h.stems)>1
        bend = u*(1.44-.44*u) if multi else u*u
        radius = r*(1.-.077*t if lock==435. and z<=lock else (1.-u)**.72)
        if lock==435. and z>lock:
            radius *= .976
        flare = max(0.,1.-max(0.,z)/(foot*3.7))**2
        distance = lean*bend+(1.-.33*t)*foot*.79 if multi else lean*bend
        xy = at(offset,a+.17*sin(6.*t+index),distance,z)
        drift = .021*foot if not u else .026*foot+5.*u
        p = add(xy,(drift*sin(9.*t),drift*sin(14.*t+.61),0.))
        yield p,max(.37,radius)+.67*r*flare


def at_height(knots,z):
    for (p,r),(q,s) in zip(knots,knots[1:]):
        if p[2]<=z<=q[2]:
            t = (z-p[2])/(q[2]-p[2])
            return mix(p,q,t),r+(s-r)*t
    raise ValueError("missing shaft height")


def roots(m,h,lod):
    if lod==3:
        return
    rng = Random(h.seed+13).uniform
    for i in range(7):
        a = tau*i/7+rng(-.19,.19)
        r = h.radius
        reach = r*rng(3.8,5.7)
        w = r*rng(.28,.49)
        path = [(0.,0.,r*1.38),at(ZERO,a,r*1.32,.56*r),
                at(ZERO,a+.09,.61*reach,r*.105),at(ZERO,a-.04,.84*reach,-.63*r),
                at(ZERO,a-.11,reach,-r*2.47)]
        tube(m,path,[w*k for k in (.91,1.,.61,.41,.094)],(8,5,3)[lod],
             TWIG,[0.]*5)
        if not lod:
            tube(m,[path[2],at(path[2],a+.85,r,-.73*r),at(path[2],a+.95,1.62*r,-2.7*r)],
                 [w*.37,w*.24,w*.088],4,TWIG,[0.]*3)


def peel(m,h,knots,index):
    # Short lifting bands whose attached edge penetrates the rough bark.
    # Curled undersides carry the warmer inner layer, with irregular torn ends.
    r = Random(h.seed+index*57).uniform
    for _ in range(18 if index==0 else 8):
        z = r(77.,min(487.,knots[-1][0][2]*.65))
        a,extent,w = r(0.,tau),r(.36,1.18),r(1.3,4.2)
        previous = None
        for i in range(7):
            u = i/6
            theta = a+extent*u
            axis = at(ZERO,theta,1.,0.)
            row = []
            for j,(v,delta,tilt) in enumerate(((0.,-.17,.48),(.64,.096,.61),(1.,.17,1.35),(.86,.24,2.16))):
                p,radius = at_height(knots,z+v*w*(.67+.43*sin(pi*u))+.24*sin(u*8.)+.14*j*r(-1.,1.))
                lift = delta-.18*abs(2.*u-1.)**4
                q = add(p,mul(axis,radius*(1.+lift)))
                n = add(mul(axis,cos(tilt)),mul(UP,-sin(tilt)))
                row.append(m.v(q,n,mul(BARK,.83+.06*j),0.,2.+u,j/3))
            if previous:
                m.join(row,previous)
            previous = row


@dataclass(frozen=True)
class Arm:
    path: tuple
    seed: int
    angle: float
    length: float
    broken: bool


def branches(h,index,knots):
    f,low,span,_,outward,count = h.stems[index]
    high = f*h.height
    for i in range(count):
        seed = h.seed*97+index*256+i
        r = Random(seed).uniform
        t = (i+r(.08,.58))/count
        p,_ = at_height(knots,low+(high-low)*t)
        a = i*2.399963+outward+r(-.28,.28)
        # Buds on the inside of a clump see less light.
        competition = 1. if len(h.stems)==1 else .79+.24*cos(a-outward)
        reach = span*(.67+.46*sin(t*pi))*(1.-t**3)*r(.74,1.08)*competition
        rise = min((high-p[2])*.87,reach*(.25+1.28*t)*r(.69,1.25))
        broken = i+2<count and r(0.,1.)<.105
        if broken:
            reach *= .39
            rise = -.31*reach
        sweep = r(-.36,.36)
        path = tuple(at(p,a+sweep*u,reach*u,rise*u+.22*reach*sin(u*pi))
                     for u in (0.,.25,.5,.75,1.))
        yield Arm(path,seed,a+sweep,reach,broken)


def blade(m,p,a,tint,flex,seed,lod):
    # Ovate blade. The primary teeth each carry a smaller secondary tooth.
    r = Random(seed).uniform
    size = r(5.6,10.1)
    base = at(p,a,r(1.2,2.8),r(-.65,.72))
    if lod==0:
        tube(m,[p,base],[.095,.048],3,TWIG,[flex,flex+.017])
    else:
        base = p
    axis = unit(at(ZERO,a,1.,r(-.53,.31)))
    left = at(ZERO,a+pi/2,1.,r(-.39,.39))
    n = unit(cross(axis,left))
    side = cross(n,axis)
    def leaf(x,y):
        pos = add(add(base,mul(axis,size*y)),mul(side,x*size))
        pos = add(pos,mul(n,size*(.31*y*(1.-y)-.23*abs(x)-.13*y*y)))
        return m.v(pos,add(n,add(mul(side,x*.69),mul(axis,.48*y-.21))),
                   mul(tint,.76+.36*y),flex+(.017 if not lod else 0.)+.087*y,10.5+x,y)
    if lod==3:
        m.faces.append((leaf(0.,0.),leaf(.51,.71),leaf(-.51,.71)))
        return
    if lod:
        l,v,b,t = leaf(-.42,.4),leaf(.42,.4),leaf(0.,0.),leaf(0.,1.)
        m.faces.extend(((b,v,l),(v,t,l)))
        return
    centre = leaf(0.,.42)
    margin = [(0.,0.),(.187,.029)]
    for j in range(6):
        for frac,scale in ((.07,.91),(.29,1.),(.49,.93),(.76,1.08)):
            y = .063+.84*(j+frac)/6
            margin.append((.391*sin(pi*(y**.68))**.84*scale,y))
    edge = [leaf(x,y) for x,y in margin]+[leaf(0.,1.)]
    edge.extend(leaf(-x,y) for x,y in reversed(margin[1:]))
    m.faces.extend((centre,a,b) for a,b in zip(edge,edge[1:]+edge[:1]))


def raceme(m,p,angle,flex):
    # Small pendant fruiting spikes clustered on the same woody node.
    for sign in (-1.,1.):
        a = angle+.35*sign
        tip = at(p,a,1.1,-1.)
        tube(m,[p,tip,at(tip,a,.76,-1.),at(tip,a,1.1,-4.),at(tip,a,.93,-4.6)],
             [.11,.15,.48,.38,.074],5,CATKIN,[flex]*5)


def ribbon(m,path,width,first,last):
    # Keep woody supports visible from the side. The edge is inclined, with
    # a nonzero terminal span under the outermost live shoot.
    axis = unit(add(path[-1],mul(path[0],-1.)))
    across = unit(cross(UP,axis))
    right = unit(add(mul(across,.58),cross(axis,across)))
    n = cross(right,axis)
    previous = None
    for i,p in enumerate(path):
        t = i/(len(path)-1)
        row = [m.v(add(p,mul(right,k*width*(1.-.78*t))),n,TWIG,
                   first+(last-first)*t,2.5+.5*k,t) for k in (-1.,1.)]
        if previous:
            m.join(previous,row)
        previous = row


def twigs(m,h,b,lod):
    young = h.stage=="sapling"
    count = 4 if young else 6
    for j in range(count):
        seed = b.seed*11+j
        r = Random(seed).uniform
        t = .23+.76*j/(count-1)
        # Match the actually sampled primary rib, including at the last tier.
        p = along(b.path[::2] if lod==3 and not young else b.path,t)
        a = b.angle+(-1 if j%2 else 1)*r(.42,1.21)
        length = (r(12.,26.) if young else r(31.,73.))*(1.-.34*t)
        lift = r(-.69,.31)*length
        end = at(p,a,length,lift)
        knee = at(p,a+.14,.62*length,.34*lift+length*.14)
        tint = mul(LEAF,r(.73,1.21)*(.88+.26*t))
        base = .31*t
        if lod==3 and not young:
            q = at(end,a,34.,-.23*length)
            spray(m,p,q,r(-1.1,1.1),36.,tint,base,.81,3)
            continue
        path = (p,knee,end)
        if not lod:
            w = .29 if young else 1.04
            tube(m,path,[w,w*.49,w*.16],4,TWIG,[base,base+.11,base+.22])
        else:
            ribbon(m,path,.43 if young else 1.42,base,base+.22)
        resolved = (j==3 and end[2]<525. and b.seed%2==0)
        if h.stage=="mature" and end[2]<593. and j in (2,5):
            resolved = True
        if young or resolved:
            # Resolved alternate leaves around a shared growing axis.
            for k in range(5):
                u = .22+.19*k
                joint = along(path,u)
                heading = a+(-1 if k%2 else 1)*r(.59,1.36)
                blade(m,joint,heading,tint,base+.22*u,seed*13+k,lod)
            if not lod and j in (3,5) and not young:
                raceme(m,knee,a,base+.11)
            continue
        for k in range(5):
            u = .17+.20*k
            joint = along(path,u)
            heading = a+(-1 if k%2 else 1)*r(.27,1.09)
            reach = r(29.,57.)
            q = at(joint,heading,reach,reach*r(-.97,.21))
            angle = r(-1.1,1.1)
            # Keep an inside and an outside branchlet. Thinning by parity
            # alone would discard every shoot on one side of the long axis.
            if lod==2 and k not in (0,1 if seed%2 else 3,4):
                continue
            hinge = base+.22*u
            spray(m,joint,q,angle,reach*(.31,.35,.52)[lod],tint,hinge,hinge+.26,lod)


def model(name,lod):
    if lod not in range(len(SIZES)):
        raise ValueError("unknown birch tier")
    h,m = HABITS[name],Mesh()
    roots(m,h,lod)
    young = h.stage=="sapling"
    for index in range(len(h.stems)):
        knots = list(stem(h,index))
        path,widths = zip(*knots)
        sides = (16,9,6,4)[lod] if young else (32,16,9,5)[lod]
        tube(m,path,widths,sides,YOUNG if young else BARK,[0.]*len(path),0)
        # The intact terminal bud has a flush cap. Reserve splintered tips
        # for the broken side shoots.
        start = len(m.points)-sides-1
        tip = m.v(path[-1],UP,TWIG,0.,.5,m.uv[-1][1]+.017)
        m.faces.extend((j,tip,j+1) for j in range(start,start+sides))
        if not lod and not young:
            peel(m,h,knots,index)
        for b in branches(h,index,knots):
            if lod==3 and b.broken:
                continue
            w = min(h.radius*.23,.39+b.length*.023)
            if lod<2:
                tube(m,b.path,[w*k for k in (1.,.71,.46,.34,.16)],(6,3)[lod],
                     TWIG if young or b.broken else YOUNG,[.31*i/4 for i in range(5)],cap=b.broken)
            else:
                ribbon(m,b.path if lod==2 or young else b.path[::2],w*1.24,0.,.31)
            if not b.broken:
                twigs(m,h,b,lod)
    return m
