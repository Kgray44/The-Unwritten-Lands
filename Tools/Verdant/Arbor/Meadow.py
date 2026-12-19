"""Low shrub, woodland ephemeral, native grass and reed. Original cm forms."""
from math import cos, sin, pi, tau
from random import Random

from Spruce import ZERO, UP, at, add, unit, mul, mix, cross, tube, along


def blade(m, origin, axis, width_axis, width, fold, curve, tint, tag, bend,
          tip_bend, segments, midrib=False, serrate=0., grass=False):
    """Along a bowed midrib, width is half the blade. The midline stays attached."""
    side = unit(width_axis)
    outward = unit(cross(side,axis))
    if segments==1 and tag==20:
        # The broad middle of the curved leaf carries its silhouette.
        mid = add(add(add(origin,mul(axis,.5)),curve),mul(outward,.56*width*fold))
        a = m.v(origin,outward,tint,bend,tag+.5,0.)
        b,c = [m.v(add(mid,mul(side,d*width)),outward,tint,(bend+tip_bend)*.5,
                   tag+.5+.5*d,.5) for d in (-1.,1.)]
        tip = m.v(add(origin,axis),outward,tint,tip_bend,tag+.5,1.)
        m.faces.extend(((a,b,c),(b,tip,c)))
        return
    row = None
    for j in range(segments+1):
        s = j/segments
        breadth = .032+s*.09+(1-s)*(.54 if grass else .09)
        breadth += (.45 if grass else .81)*sin(pi*s)**.72
        if j%2 and j<segments:
            breadth += serrate
        if segments==1:
            breadth = .85 if not j else .55
        base = add(add(origin,mul(axis,s)),mul(curve,4*s*(1.-s)))
        tangent = add(axis,mul(curve,4.-8.*s))
        normal = unit(cross(side,tangent))
        across = []
        for d in ((-1.,0.,1.) if midrib else (-1.,1.)):
            f = d*width*breadth
            lift = fold*abs(f)*sin(pi*s)
            p = add(add(base,mul(side,f)),mul(outward,lift))
            n = add(normal,mul(side,-d*fold))
            pigment = mul(tint,(.77+.31*s)*(.97 if d else 1.14))
            across.append(m.v(p,n,pigment,(1.-s)*bend+s*tip_bend,tag+.5+.5*d,s))
        if row:
            m.join(row,across)
        row = across


def stalk(m, path, angle, radius, color, weights, lod):
    if lod<3:
        n = len(path)-1
        tube(m,path,[radius*(1-.62*j/n) for j in range(n+1)],(6,4,3)[lod],color,weights)
        return
    last = None
    side = (-sin(angle),cos(angle),0.)
    for j,p in enumerate(path):
        normal = cross(side,add(path[min(len(path)-1,j+1)],mul(path[max(j-1,0)],-1)))
        row = [m.v(add(p,mul(side,d*radius)),normal,color,weights[j],2.5+.5*d,j/(len(path)-1))
               for d in (-1.,1.)]
        if last:
            m.join(last,row)
        last = row


def fruit(m, base, w, tint, weight, lod):
    """Bloom and five-point calyx on the top of a berry."""
    center = add(base,mul(UP,w*.86))
    sides = (10,6,4)[lod]
    low = m.v(base,mul(UP,-1.),tint,weight,22.5,0.)
    prev = None
    for z in ((-.76,-.19,.44,.87),(-.57,.29,.83),(-.48,.63))[lod]:
        radius = w*(1-z*z)**.5
        row = []
        for j in range(sides+1):
            a = tau*(j%sides)/sides
            star = 1.25 if lod==0 and z>.8 and j%2 else 1.
            pt = at(center,a,star*radius,.86*w*z)
            n = (cos(a)*radius,sin(a)*radius,z*w)
            c = mul(tint,1.+.31*z)
            row.append(m.v(pt,n,c,weight,22+j/sides,(z+1)*.5))
        if prev:
            m.join(prev,row)
        else:
            m.faces.extend((low,a,b) for a,b in zip(row,row[1:]))
        prev = row
    eye = m.v(add(center,mul(UP,.71*w)),UP,mul(tint,.25),weight,22.5,1.)
    m.faces.extend((a,eye,b) for a,b in zip(prev,prev[1:]))


def blueberry(m, h, lod):
    for i in range(6):
        r = Random(h.seed+i).uniform
        a = 2.39996*i+r(-.28,.28)
        root = at(ZERO,a,r(.3,3.),-2.5)
        length = r(11.,24.)
        height = r(23.,45.)
        woody = (.134,.063,.027)
        n = 6
        path = [at(root,a+.18*sin(t*pi),length*t**1.42,height*t+2*sin(pi*t))
                for t in (j/n for j in range(n+1))]
        weights = [.56*(j/n)**1.8 for j in range(n+1)]
        stalk(m,path,a,.26,woody,weights,lod)
        spur = along(path,.48)
        f = along([(x,) for x in weights],.48)[0]
        b = a+1.16
        shoot = [spur,at(spur,b,6.,5.),at(spur,b+.23,10.,12.)]
        stalk(m,shoot,b,.145,woody,[f,f+.15,f+.38],lod)
        for curve,az,low,high in ((path,a,.25,.56),(shoot,b,.0,f+.38)):
            # Alternating elliptic leaves along each live shoot.
            nleaf = 9 if curve is path else 6
            for j in range(nleaf):
                u = (j+.64)/nleaf
                t = low+(1.-low)*u
                leaf = along(curve,t)
                v = az+(-1 if j%2 else 1)*r(.89,1.56)
                size = r(2.75,4.74)
                col = mul((.043,.137,.048),r(.77,1.25))
                bend = along([(x,) for x in weights],t)[0] if curve is path else along(
                    [(f,),(f+.15,),(high,)],t)[0]
                direction = at(ZERO,v,size,size*r(-.19,.55))
                blade(m,leaf,direction,(sin(v),-cos(v),0.),(.87,.89,.96,1.12)[lod],
                      .27,(0.,0.,size*.13),col,20,bend,bend+.14,(10,5,3,1)[lod],
                      lod==0,.085 if not lod else 0.)
        if lod<3:
            for j in range(3 if lod<2 else 1):
                v = a+tau*j/3
                foot = at(path[-1],v,.71,.45-.19*j)
                tube(m,[path[-1],foot],[.06,.043],3,woody,[.56,.58])
                fruit(m,foot,.49,(.049,.074,.136),.58,lod)


def trillium(m, h, lod):
    # A single dark flower carried above three large leaflike bracts.
    a = Random(h.seed).uniform(0.,tau)
    node = at(ZERO,a,1.3,25.)
    rim = at(node,a,4.2,5.4)
    stalk(m,[mul(UP,-2.),at(ZERO,a-.7,1.4,13.),node,rim],a,.24,
          (.143,.167,.046),[0.,.09,.43,.51],lod)
    for i in range(3):
        b = a+tau*i/3
        size = (12.,10.4,11.2)[i]
        blade(m,node,at(ZERO,b,size,-.86),(sin(b),-cos(b),0.),4.75,.27,(0.,0.,2.17),
              (.056,.141,.039),20,.43,.68,(10,6,4,3)[lod],lod<2)
    face = unit(at(ZERO,a,1.,-.27))
    across = (-sin(a),cos(a),0.)
    rise = cross(face,across)
    for i in range(6):
        b = tau*i/6+.24
        out = add(mul(across,cos(b)),mul(rise,sin(b)))
        side = cross(out,face)
        petal = i%2==0
        if petal or lod<3:
            blade(m,rim,mul(out,2.81 if petal else 2.45),side,1.13 if petal else .635,
                  .21,mul(face,.44 if petal else -.24),(.206,.014,.029) if petal else (.097,.139,.044),
                  24 if petal else 20,.51,.57,(8,5,3,2)[lod],lod==0)
        if lod<2:
            p = add(rim,mul(out,.24))
            q = add(add(p,mul(face,.73)),mul(out,.28))
            tube(m,[p,q],[.05,.065],4,(.49,.36,.17),[.51,.52])
            tube(m,[q,add(q,mul(face,.36))],[.093,.062],4,(.73,.61,.39),[.52,.53],cap=True)
    tube(m,[rim,add(rim,mul(face,.49)),add(rim,mul(face,.82))],[.24,.37,.17],
         (9,6,4,3)[lod],(.093,.008,.024),[.51,.52,.53],cap=True)


def inflorescence(m, hub, a, reed, lod):
    # A loose branched panicle above the reed, a bent awned spike on rye.
    color = (.34,.207,.111) if reed else (.44,.335,.124)
    tip = at(hub,a,3.7 if reed else 13.,23. if reed else -5.)
    path = [hub,at(hub,a,2.,9.) if reed else at(hub,a,4.2,3.3),tip]
    side = (sin(a),-cos(a),0.)
    if lod>=2:
        for k in range(2):
            secondary = unit(cross(side,add(tip,mul(hub,-1.))))
            width_axis = add(side,mul(secondary,.79 if k else -.79))
            curve = add(path[1],mul(mix(hub,tip,.5),-1))
            blade(m,hub,add(tip,mul(hub,-1.)),width_axis,2.38 if reed else 1.21,.0,
                  curve,color,28,.72,.96,4 if lod==2 else 2)
        return
    tube(m,path,[.13,.084,.041],4,color,[.72,.84,.96])
    for i in range(16):
        t = .055+.91*i/16
        base = along(path,t)
        b = a+2.39996*i
        weight = .72+.24*t
        if reed:
            axis = at(ZERO,b,4.2*(1.-t)+.93,5.5*(1.-t)+2.1)
        else:
            axis = at(ZERO,b,.95,.22)
            axis = add(axis,mul(unit(add(along(path,t+.044),mul(base,-1))),2.1))
        for k in range(3 if not lod else 1):
            direction = add(axis,at(ZERO,b+pi*.5,(k-1)*.39 if not lod else 0.,.12*k))
            blade(m,base,direction,(sin(b),-cos(b),0.),.24 if not lod else .48,.0,
                  (0.,0.,.21),color,28,weight,weight+.036,2 if not lod else 1)
            if not reed and not lod:
                start = add(base,direction)
                blade(m,start,mul(direction,1.21),(sin(b),-cos(b),0.),.032,0.,ZERO,
                      color,28,weight+.036,weight+.04,1)


def grass(m, h, lod):
    reed = h.stock=="Reed"
    for i in range(3 if reed else 5):
        r = Random(h.seed+i).uniform
        a = i*2.39996+r(-.31,.31)
        root = at(ZERO,a,r(1.,4.3),-3.)
        height = r(118.,156.) if reed else r(81.,112.)
        lean = r(3.,8.)
        n = (8,6,4,4)[lod]
        path = [at(root,a,lean*t**1.6,t*height) for t in (j/n for j in range(n+1))]
        weights = [.72*(j/n)**1.58 for j in range(n+1)]
        stalk(m,path,a,.39 if reed else .21,(.197,.123,.046) if reed else (.149,.221,.073),
              weights,lod)
        for j in range(8):
            t = .12+.102*j
            b = a+pi*j+r(-.33,.33)
            base = along(path,t)
            length = r(15.,21.) if reed else r(11.,15.)
            direction = at(ZERO,b,length,r(-6.,6.)+12.*t)
            lateral = (sin(b),-cos(b),0.)
            tint = (.31,.21,.086) if j==0 else mul((.117,.196,.048),r(.84,1.18))
            f = along([(x,) for x in weights],t)[0]
            blade(m,base,direction,lateral,1.5 if reed else .69,.42,(0.,0.,length*.44),
                  tint,26,f,min(1.,f+.23),(9,5,3,3)[lod],lod==0,grass=True)
        inflorescence(m,path[-1],a,reed,lod)
