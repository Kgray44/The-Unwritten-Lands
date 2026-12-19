"""Acer saccharum. Opposite growth, palmate leaves and fallen wood in cm."""
from dataclasses import dataclass
from math import sin, cos, pi, tau
from random import Random

from Spruce import (Mesh, ZERO, UP, ROOT, PADDING, SILVER, at, add, unit, mul,
                    mix, cross, tube, along)

SIZES = [1., .42, .145, .055]
BARK = (.157, .123, .092)
NEW = (.182, .081, .045)
LEAF = (.079, .187, .034)


@dataclass(frozen=True)
class Maple:
    seed: int
    stage: str
    height: float
    radius: float
    spread: float
    first: float
    nodes: int
    compliance: float
    lean: float
    intent: str


HABITS = {
    "Whip": Maple(41048, "sapling", 204, 1.85, 52, 44, 7, .96, 15, "decorative"),
    "Crown": Maple(77139, "mature", 1080, 16.5, 313, 264, 9, .72, 44, "requires-authority"),
    "Elder": Maple(93217, "ancient", 1260, 43, 477, 226, 10, .49, -97, "requires-authority"),
    "Windfall": Maple(55877, "fallen", 587, 27, 0, 0, 0, 0., 0, "requires-authority"),
}


def trunk(h, t):
    return (h.lean*t*t + h.radius*.39*sin(7*t),
            .61*h.radius*sin(t*11)*t + h.lean*.18*t, h.height*t)


@dataclass(frozen=True)
class Branch:
    path: tuple
    seed: int
    azimuth: float
    reach: float
    dead: bool


def limbs(h):
    # Nodes alternate planes. Suppressed/damaged opposites leave visible stubs.
    rng = Random(h.seed)
    juvenile = h.stage=="sapling"
    for node in range(h.nodes):
        f = node/h.nodes
        t = h.first/h.height+(1.-h.first/h.height)*f
        base = trunk(h,t)
        azimuth = h.seed*.003 + node*pi/2 + rng.uniform(-.33,.33)
        for sign in (0,1):
            seed = h.seed*41 + node*2 + sign
            r = Random(seed).uniform
            a = azimuth + pi*sign
            dead = r(0.,1.) < (.20 if h.stage=="ancient" else .06) and node+1<h.nodes
            reach = h.spread*(.57+.55*sin(pi*(f+.07)))*r(.77,1.15)
            rise = (h.height-base[2])*r(.34,.77)
            if node==0 and not juvenile:
                rise = reach*r(-.24,.14)
            if dead:
                reach *= .39
                rise *= .32
            bend = r(-.32,.32)
            path = tuple(at(base,a+bend*u,reach*u,rise*(u+.51*u*(1-u))
                            -reach*.09*sin(tau*u)) for u in (0.,.25,.5,.75,1.))
            yield Branch(path,seed,a+bend,reach,dead)


# From the petiole notch clockwise around one half of the blade. The high
# silhouette has two smaller basal lobes and irregular teeth on five points.
HALF = ((0.,0.),(.19,-.046),(.315,.008),(.30,.083),(.484,.162),(.29,.227),
        (.266,.314),(.423,.337),(.409,.408),(.551,.505),(.459,.557),
        (.496,.658),(.269,.571),(.184,.537),(.168,.651),(.209,.786),
        (.139,.749),(.111,.845),(.067,.833),(0.,1.))


def pair_angles(heading, node):
    # Opposite petioles with each successive pair turned through 90 degrees.
    a = heading+.93+node*pi/2
    return a,a+pi


def blade(m, joint, a, r, tint, flex, lod=0):
    # Angularly paired petioles share the exact terminal node and its weight.
    size = r(8.,14.7)
    base = at(joint,a,r(5.,7.5),r(-1.3,2.))
    if lod==0:
        tube(m,[joint,base],(.11,.065),3,NEW,(flex,flex+.028))
    elif lod < 3:
        m.bough([joint,base],.16,NEW,flex+.028,base=flex)
    forward = unit(at(ZERO,a,1.,r(-.43,.32)))
    side = at(ZERO,a+pi/2,1.,r(-.52,.52))
    normal = unit(cross(forward,side))
    lateral = unit(cross(normal,forward))
    fold, arch = r(.15,.36), r(.04,.14)

    def vertex(x,y):
        height = (arch*y*(1-y)*4-fold*abs(x)-.11*y*y)*size
        v = add(add(add(base,mul(forward,y*size)),mul(lateral,x*size)),mul(normal,height))
        n = add(normal,add(mul(lateral,fold*(1 if x>0 else -1 if x<0 else 0)),
                           mul(forward,.22*y-4*arch*(1-2*y))))
        return m.v(v,n,mul(tint,.83+.31*y),flex+.028+.088*max(0.,y),10.5+x*.86,y)

    if lod==3:
        # A single blade triangle grows from the same attachment as the
        # petiole. Its projected area includes the stem at long range.
        foot = m.v(joint,normal,mul(tint,.81),flex,10.5,0.)
        m.faces.append((foot,vertex(.43,.69),vertex(-.43,.69)))
        return
    if lod:
        foot = vertex(0.,0.)
        left = vertex(-.505,.42)
        right = vertex(.505,.42)
        end = vertex(0.,1.)
        if lod>1:
            m.faces.extend(((foot,right,left),(left,right,end)))
        else:
            center = vertex(0.,.4)
            edge = [foot,vertex(.34,.11),right,vertex(.31,.66),end,
                    vertex(-.31,.66),left,vertex(-.34,.11)]
            m.faces.extend((center,b,c) for b,c in zip(edge,edge[1:]+edge[:1]))
        return
    pivot = vertex(0.,.32)
    edge = [vertex(x,y) for x,y in HALF]
    edge.extend(vertex(-x,y) for x,y in HALF[-2:0:-1])
    m.faces.extend((pivot,b,c) for b,c in zip(edge,edge[1:]+edge[:1]))


def spray(m,p,q,angle,span,shade,hinge,flex,lod):
    # The central rib follows the actual woody shoot. Tag 6 = resolved leaf
    # pairs at intermediate range. Tag 8 = coalesced, low-frequency crown.
    axis = unit(add(q,mul(p,-1)))
    right = unit(cross(UP,axis))
    across = add(mul(right,cos(angle)),mul(cross(axis,right),sin(angle)))
    n = cross(axis,across)
    center_u = 6.5 if lod<2 else 8.5
    last = []
    rows = ((0.,0.),(.35,1.),(.77,.89),(1.,0.)) if lod<2 else ((0.,0.),(.54,1.23),(1.,0.))
    for t, width in rows:
        center = mix(p,q,t)
        row = []
        for k in ((0,) if not width else (-1,0,1) if lod==0 else (-1,1)):
            v = add(center,mul(across,k*span*width))
            if lod==0:
                v = add(v,mul(n,-.34*abs(k)*span*width))
            norm = add(add(n,mul(across,k*.37)),mul(UP,.66))
            row.append(m.v(v,norm,mul(shade,.77+.31*t),hinge+(flex-hinge)*t,center_u+k*.5,t))
        if len(last)==1:
            m.faces.extend((last[0],b,a) for a,b in zip(row,row[1:]))
        elif last and len(row)==1:
            m.faces.extend((a,b,row[0]) for a,b in zip(last,last[1:]))
        elif last:
            for a,b,c,d in zip(last,last[1:],row,row[1:]):
                m.faces.extend(((a,b,c),(b,d,c)))
        last = row


def shoots(m,h,b,lod):
    young = h.stage=="sapling"
    # Keep three levels of woody growth even in an open crown. Each child
    # stream is independent from any leaf omission on a coarser mesh.
    nodes = 2 if young else 4
    for j in range(nodes):
        t = .32+.65*j/(nodes-1)
        joint = along(b.path,t)
        for i in range(2):
            seed = b.seed*19+2*j+i
            r = Random(seed).uniform
            a = b.azimuth + (1 if i else -1)*r(.54,1.49)
            reach = (r(14.,30.) if young else h.spread*r(.25,.56))*(1.-.31*t)
            lift = reach*r(.27,1.02)
            elbow = at(joint,a-.17,reach*.46,lift*.31)
            tip = at(joint,a,reach,lift)
            hinge = .33*t
            color = mul(LEAF,r(.66,1.27))
            if lod==3 and not young:
                if j in (0,nodes-1):
                    width = min(116.,reach*.57+34.)
                    if not j and h.intent=="existing-proxy":
                        # Merge the inner pair into the same far spray.
                        width *= 1.35 if h.lean<50. else 1.17
                    spray(m,joint,at(tip,a,61.,22.),r(-1.,1.),
                          width,color,hinge,.81,3)
                continue
            if lod==0:
                radius = .31 if young else 1.91
                tube(m,[joint,elbow,tip],(radius,.53*radius,.32*radius),4,NEW,(hinge,hinge+.071,hinge+.142))
            else:
                m.bough([joint,elbow,tip],.35 if young else 1.95,NEW,hinge+.142,base=hinge)
            if young:
                for k in range(3):
                    f = .29+.35*k
                    p = along((joint,elbow,tip),f)
                    for angle in pair_angles(a,k):
                        blade(m,p,angle,r,color,hinge+.142*f,lod)
                continue
            for k in range(9):
                f = .16+.8*k/8
                p = along((joint,elbow,tip),f)
                heading = a+(-1 if k%2 else 1)*r(.46,1.48)
                length = r(46.,91.)*(1.12-.31*f)
                q = at(p,heading,length,r(-.68,.77)*length)
                roll = r(-1.16,1.16)
                shade = mul(color,r(.83,1.16))
                if lod==2 and k%4 in (2,3):
                    continue
                base = hinge+.142*f
                # Physical, cupped leaves on reachable outer shoots.
                low = q[2] < (366 if h.intent=="existing-proxy" else 325)
                if lod==0 and low and k>=7:
                    tube(m,[p,q],(.45,.13),3,NEW,(base,base+.18))
                    rnd = Random(seed*23+k).uniform
                    for pair in range(5):
                        u = .27+.18*pair
                        for angle in pair_angles(heading,pair):
                            blade(m,mix(p,q,u),angle,rnd,shade,base+.18*u)
                else:
                    width = min(30.,length*.54)*(1.,1.09,1.51)[lod]
                    spray(m,p,q,roll,width,shade,base,base+.28,lod)
                    if lod==0:
                        spray(m,mix(p,q,.18),at(q,heading,.7,8.),roll+1.53,width*.83,
                              shade,base+.28*.18,base+.31,1)


def windfall(m,h,lod):
    # A detached, snapped stem. Leave the crown and upright root frame off it.
    r = Random(h.seed).uniform
    path = [(h.height*(t-.5),17*sin(5*t),12.+7*sin(4*t)) for t in (0.,.17,.36,.57,.74,.89,1.)]
    widths = [h.radius*w for w in (1.,.96,.84,.74,.69,.56,.47)]
    sides = (28,14,8,5)[lod]
    tube(m,path,widths,sides,SILVER,[0.]*7,0,True)
    # Close the broken end with exposed wood, then grow splinters from it.
    heart = m.v(path[0],(-1.,0.,0.),(.30,.20,.119),0.,.5,-.01)
    m.faces.extend((heart,i,i+1) for i in range(sides))
    stubs = [(i,r(44.,92.),r(19.,53.)) for i in (1,2,4,5)]
    if lod<=1:
        for i in range(11):
            a = i*tau/11
            q = add(path[0],(1.,cos(a)*18.,sin(a)*18.))
            stem = [q,add(q,(-r(7.,35.),r(-3.,3.),r(-3.,3.)))]
            tube(m,stem,(5.5,1.1),5,SILVER,(0.,0.),cap=True)
    for i,length,lift in stubs:
        p = path[i]
        a = 1.3 if i%2 else -1.4
        stem = [p,at(p,a,31.,24.),at(p,a+.21,length,lift)]
        tube(m,stem,(7.,4.,2.),(9,6,4,3)[lod],SILVER,(0.,0.,0.),cap=True)


def model(name,lod):
    if lod not in range(4):
        raise ValueError("Unknown maple tier")
    m,h = Mesh(),HABITS[name]
    if h.stage=="fallen":
        windfall(m,h,lod)
        return m
    sapling = h.stage=="sapling"
    # Include all whorl nodes in the shaft, even at the final tier.
    nodes = list(limbs(h))
    levels = sorted({-h.radius*1.5/h.height,0.,.027,.095,1.} |
                    {b.path[0][2]/h.height for b in nodes})
    radii = [h.radius*(.067+.94*(1-max(0.,t))**.77+.72*max(0.,1.-max(t,0.)/.088)**2)
             for t in levels]
    tube(m,[trunk(h,t) for t in levels],radii,(13 if sapling else 43,17,9,5)[lod],
         BARK,[0.]*len(levels),0,True)
    if lod<3:
        for i in range(7):
            a = tau*i/7+h.seed
            reach = h.radius*(4.1+sin(7*a+i))
            path = [trunk(h,.025),at(ZERO,a,h.radius*1.36,.31*h.radius),
                    at(ZERO,a+.18,.67*reach,.11*h.radius),at(ZERO,a-.09,reach,-.63*reach)]
            tube(m,path,[h.radius*k for k in (.55,.66,.34,.11)],(9,6,3)[lod],BARK,[0.]*4)
    for b in nodes:
        radius = h.radius*(.14+.31*(1.-b.path[0][2]/h.height))
        if lod<2:
            tube(m,b.path,[radius*k for k in (1.,.72,.58,.34,.12)],(8,4)[lod],
                 SILVER if b.dead else BARK,[.33*i/4 for i in range(5)],cap=b.dead)
        else:
            m.bough(b.path,radius,BARK,.33)
        if not b.dead:
            shoots(m,h,b,lod)
    return m
