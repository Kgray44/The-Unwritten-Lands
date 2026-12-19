"""Windward forest floor. Local substrates only, in cm. No scatter or game state."""
from dataclasses import dataclass
from math import sin, cos, pi, tau, sqrt
from random import Random

from Spruce import (Mesh, ZERO, UP, ROOT, at, add, unit, mul, mix, cross, tube,
                    along)
from Meadow import blueberry, trillium, grass

SIZES = [1., .129, .047, .019]
PADDING = (5., 5., 2.)


@dataclass(frozen=True)
class Form:
    seed: int
    species: str
    stage: str
    stock: str
    height: float
    compliance: float
    support: str


HABITS = {
    "Christmas": Form(31537, "polystichum_acrostichoides", "fertile", "Fern", 49, .76, "humus"),
    "Cushion": Form(13719, "leucobryum_glaucum", "sporophyte", "Moss", 6, 0., "humus"),
    "Dog": Form(75401, "peltigera_canina", "foliose", "Moss", 1, 0., "mossy-soil"),
    "Orange": Form(23108, "mycena_leaiana", "fruiting", "Fungi", 7, 0., "deciduous-wood"),
    "Lowbush": Form(18227, "vaccinium_angustifolium", "fruiting", "Bilberry", 45, .46, "acidic-soil"),
    "WakeRobin": Form(38171, "trillium_erectum", "spring", "Sorrel", 33, .41, "humus"),
    "Rye": Form(27183, "elymus_canadensis", "awned", "Oat", 111, .95, "meadow"),
    "Plume": Form(93479, "phragmites_australis_americanus", "panicled", "Reed", 173, .91, "moist-bank"),
}


def padding(name):
    return PADDING if HABITS[name].compliance else ZERO


def strip(m, rows, normal, color, tag, flex):
    prev = None
    for v, pts in rows:
        row = [m.v(p, normal, mul(color, .78+.33*v), flex(v),
                   tag+j/(len(pts)-1), v) for j,p in enumerate(pts)]
        if prev:
            m.join(prev,row)
        prev = row


def fern(m, h, lod):
    for i in range(11):
        r = Random(h.seed+i).uniform
        a = i*2.39996+r(-.19,.19)
        fertile = i < 3
        reach = r(14,25) if fertile else r(25,36)
        height = r(41,49) if fertile else r(11,34)
        bow = r(11,19)
        root = at(ZERO, a, r(.8,2.7), -2.)
        # Arc lengths, lobe identity and hinge weights survive reduction.
        n = (16, 9, 7, 9)[lod]
        path = [at(root, a+.13*sin(pi*t), reach*(.34*t+.66*t*t),
                   height*t+4*bow*t*(1-t)) for t in (j/n for j in range(n+1))]
        weights = [(.98*j/n)**1.7 for j in range(n+1)]
        tint = mul((.044,.125,.035),r(.76,1.24))
        if lod==3:
            # The entire frond is now only a few pixels wide. Retain the
            # same arch, narrowing of fertile fronds and hinge weights.
            B = (-sin(a),cos(a),0.)
            row = None
            for j,(p,f) in enumerate(zip(path,weights)):
                s = (j/n-.22)/.78
                width = .21 if s<0 else 1.16+3.45*sin(pi*(.18+.82*s))**.77
                if fertile and s>=2/3:
                    width *= .52
                T = add(path[min(n,j+1)],mul(path[max(0,j-1)],-1))
                normal = cross(T,B)
                outer = [m.v(add(p,mul(B,d*width)),normal,tint,f,4.5+.5*d,j/n) for d in (1,-1)]
                if row:
                    m.join(row,outer)
                row = outer
            continue
        hinges = [(v,) for v in weights]
        tube(m,path,[.24-.17*j/n for j in range(n+1)], (5,3,3)[lod],
             (.13,.16,.048),weights)
        steps = (22,22,11)[lod]
        for k in range(steps):
            for side in (-1,1):
                s = (k+(.26 if side>0 else .68))/steps
                t = .22+.77*s
                hub = along(path,t)
                f = along(hinges,t)[0]
                T = unit(add(along(path,t+.005), mul(along(path,t-.005),-1)))
                B = (-sin(a),cos(a),0.)
                N = unit(cross(T,B))
                end = fertile and s>=2/3
                size = (2.1+4.5*sin(pi*(.18+.82*s))**.77)*(.63 if end else 1.)
                width = (.93-.56*s**3)*(.68 if end else 1.)*(2.12 if lod==2 else 1.)
                axis = unit(add(mul(B,side),mul(T,.24+.44*s)))
                # The upward-facing ear is on the distal side of each pinna.
                layout = (((0.,.14,.20),(.12,.73,1.55),(.25,.92,.71),
                           (.62,.86,.87),(.88,.53,.54),(1.,.04,.05)),
                          ((0.,.3,.4),(.17,.95,1.37),(.74,.77,.74),(1.,.08,.06)),
                          ((0.,.85,1.),(1.,.41,.37)))[lod]
                rows = []
                for v, left, right in layout:
                    p = add(add(hub,mul(axis,v*size)),mul(N,-.12*size*v*v))
                    outline = [-left,right] if side>0 else [right,-left]
                    if not lod:
                        outline.insert(1,0.)
                    lift = .19*width if v>0. else 0.
                    pts = [add(add(p,mul(T,d*width)),mul(N,lift*abs(d))) for d in outline]
                    rows.append((v,pts))
                strip(m,rows,N,tint,6 if end else 4,lambda v:min(1.,f+.095*v))


def ring(m, center, radius, rise, tilt, count, tint, tag, v, wobble=0.):
    row = []
    for j in range(count+1):
        a = tau*(j%count)/count
        dr = wobble*(.047*sin(3*a+center[0])+.033*cos(5*a+center[1]))
        p = at(center,a,radius*(1+dr),rise+radius*dr*.43)
        n = (cos(a),sin(a),tilt)
        row.append(m.v(p,n,mul(tint,1.+dr*2.),0.,tag+j/count,v))
    return row


def seal(m, row, center, tint, tag):
    tip = m.v(center,UP,tint,0.,tag+.5,1.)
    m.faces.extend((a,tip,b) for a,b in zip(row,row[1:]))
    return tip


def on_dome(m, rings, angle, distance):
    """Follow Mesh.join's actual triangle diagonal, including the pole fan."""
    along_ring = (angle/tau%1.)*(len(rings[0][1])-1)
    j = int(along_ring)
    x = along_ring-j
    for (lo,bottom),(hi,top) in zip(rings,rings[1:]):
        if hi<=distance<=lo:
            y = (lo-distance)/(lo-hi)
            a,b,c,d = (m.points[k] for k in (bottom[j],bottom[j+1],top[j],top[j+1]))
            if top[j]==top[j+1]:
                return mix(mix(a,b,x),c,y)
            if x+y>1:
                a,x,y = d,1-y,1-x
            return add(mul(a,1-x-y),add(mul(b,x),mul(c,y)))
    raise ValueError("shoot outside cushion")


def moss(m, h, lod):
    for i,(x,y,w,z) in enumerate(((0,0,6.8,4.1),(5.2,-3.,4.8,2.6),(-4.7,3.4,4.,2.8))):
        r = Random(h.seed+i).uniform
        p = (x,y,0.)
        sides = (24,13,8,6)[lod]
        tint = mul((.14,.215,.08),r(.82,1.15))
        row = ring(m,p,w,-.67,0.,sides,mul(tint,.33),8,0.,1.)
        rings = [(1.,row)]
        for u in ((.1,.3,.58,.8,.95),(.19,.57,.89),(.29,.76),(.63,))[lod]:
            upper = ring(m,p,w*sqrt(1-u*u),u*z,u*w/(z*sqrt(1-u*u)),sides,
                         mul(tint,.54+.72*u),8,u,1.)
            m.join(row,upper)
            row = upper
            rings.append((sqrt(1.-u*u),row))
        pole = seal(m,row,(x,y,z),tint,8)
        rings.append((0.,[pole]*(sides+1)))
        if lod==0:
            for j in range(round(w*w*4)):
                a, d = j*2.39996, sqrt(r(0.,.92))
                start = add(on_dome(m,rings,a,d),(0.,0.,-.035))
                L = r(.46,.74)
                for k in range(5):
                    b = a+tau*k/5
                    end = at(start,b,.32*L,L)
                    mid = mix(start,end,.54)
                    normal = (-cos(b),-sin(b),.32)
                    pts = [at(mid,b+pi/2,offset,0.) for offset in (-.09,.09)]
                    leaf = [m.v(q,normal,mul(tint,.81+.61*v),0.,10+u,v)
                            for q,u,v in ((start,.5,0.),(pts[0],0.,.54),(pts[1],1.,.54),(end,.5,1.))]
                    a0,b0,c0,d0 = leaf
                    m.faces.extend(((a0,c0,b0),(c0,d0,b0)))
    # Sparse inclined capsules rise on reddish setae over the largest dome.
    if lod<2:
        r = Random(h.seed*19).uniform
        for j in range(7):
            a,d = j*2.39996,r(.4,3.8)
            start = at(ZERO,a,d,4.1*sqrt(1-(d/6.8)**2)-.32)
            end = at(start,a,.43,r(1.8,2.9))
            tube(m,[start,end],[.026,.018],3,(.22,.058,.019),[0.,0.])
            tube(m,[end,at(end,a,.16,.067),at(end,a,.33,.04)],[.035,.085,.021],
                 5 if not lod else 3,(.24,.11,.035),[0.]*3,cap=True)


def lichen(m, h, lod):
    r = Random(h.seed).uniform
    lobes = 19
    # One continuous, pleated thallus. Narrow sinuses and unequal margins.
    lengths = [r(4.6,8.1) for _ in range(lobes)]
    count = lobes*(10,5,3,2)[lod]
    row = None
    tint = (.19,.196,.155)
    hub = m.v((0.,0.,-.05),UP,tint,0.,12.5,0.)
    for t in ((.24,.49,.67,.79,.91,.97,1.),(.33,.68,.91,1.),(.51,.9,1.),(.74,1.))[lod]:
        outer = []
        for j in range(count+1):
            a = tau*(j%count)/count
            l = (j%count)*lobes/count
            i = int(l)
            v = l-i
            peak = sin(pi*v)**.38
            if lod==3:
                peak = max(.34,peak)
            radius = t*(4.7+.43*sin(3*a))+t**3*((lengths[i]-3.6)*peak-1.)
            height = .31+.09*sin(7*a)*t+.11*sin(4*a+t*8)*t
            height += t**4*(.19+.46*cos(5*a)+.28*sin(37*a)+.22*peak)
            p = at(ZERO,a,radius,height)
            normal = (-.48*t*cos(a),-.48*t*sin(a),1.)
            color = mul(tint,(.88+.19*cos(2*a)+.13*sin(7*a))*(1+.37*t**6))
            outer.append(m.v(p,normal,color,0.,12+j/count,t))
        if row:
            m.join(outer,row)
        else:
            m.faces.extend((b,a,hub) for a,b in zip(outer,outer[1:]))
        row = outer
    if not lod:
        for j in range(0,count,5):
            p = m.points[row[j]]
            if p[2]>.1:
                tube(m,[p,at(p,j*.93,.11,-p[2]-.19)],[.038,.016],3,
                     (.145,.116,.083),[0.,0.])


def cluster(m, h, lod):
    # Clumped on a hardwood support. Distinct stipe curves and bell depths.
    for i,(a,d,z,w) in enumerate(((0.,0.,6.1,1.86),(.36,3.,4.6,1.25),(2.,2.2,3.5,1.03),
                                  (3.1,3.3,5.1,1.54),(4.6,2.6,3.8,.91),(5.22,2.,5.2,.66))):
        r = Random(h.seed+i).uniform
        base = at(ZERO,a,d*.52,-.6)
        top = at(ZERO,a,d,z)
        path = [base,at(base,a+r(-.4,.4),d*.52,z*.54),top]
        tube(m,path,[.145,.114,.098],(8,5,3,3)[lod],(.49,.173,.037),[0.]*3)
        bell = r(.55,.81)
        cap = mul((.58,.112,.017),r(.8,1.22))
        sides = (28,13,7,5)[lod]
        gill = (.59,.238,.119)
        rim = ring(m,top,w,-.20*w,-2.,sides,gill,16,1.,.45)
        if lod==3:
            hub = m.v(add(top,(0.,0.,-.07)),(0.,0.,-1.),gill,0.,16.5,0.)
            m.faces.extend((hub,j,k) for j,k in zip(rim,rim[1:]))
        else:
            inner = ring(m,top,.08,-.07,-1.,sides,gill,16,0.)
            m.join(inner,rim)
        if not lod:
            for j in range(sides):
                p,q = m.points[inner[j]],m.points[rim[j]]
                start = p if j%2==0 else mix(p,q,.35)
                end = mix(p,q,.96)
                n = (-sin(j*tau/sides),cos(j*tau/sides),0.)
                rows = [(v,[u,add(u,mul(UP,-w*e))]) for v,u,e in
                        ((0.,start,.04),(.58,mix(start,end,.58),.155),(1.,end,.018))]
                strip(m,rows,mul(n,-1.),gill,18,lambda _:0.)
        row = ring(m,top,w,-.20*w,.02,sides,cap,14,0.,.45)
        for v in ((.12,.41,.64,.85,.97),(.21,.67,.9),(.38,.8),(.63,))[lod]:
            radius = w*sqrt(1-v*v)
            upper = ring(m,top,radius,w*(bell*v-.20),v*w/(bell*radius),sides,
                         mul(cap,.96+.26*v),14,v,.45)
            m.join(row,upper)
            row = upper
        seal(m,row,add(top,mul(UP,w*(bell-.20))),cap,14)


def model(name, lod):
    if not 0<=lod<len(SIZES):
        raise ValueError("unknown floor tier")
    m = Mesh()
    {"Christmas":fern,"Cushion":moss,"Dog":lichen,"Orange":cluster,
     "Lowbush":blueberry,"WakeRobin":trillium,"Rye":grass,"Plume":grass}[name](m,HABITS[name],lod)
    return m
