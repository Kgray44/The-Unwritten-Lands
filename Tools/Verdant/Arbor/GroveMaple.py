"""Windward sugar maple canopy forms for the existing upright trunk proxy.

The survey owns the pose. Never lower, rotate, rescale or create an anchor here.
"""
from dataclasses import replace
from math import sin, cos, tau, hypot
from random import Random

from Maple import (HABITS as LIBRARY, SIZES, BARK, SILVER, limbs, shoots, Mesh,
                   ROOT, PADDING, add, at, mul, tube, ZERO)


# A single approved shaft under two different architectures. Vault grows
# towards an overhead gap. Reach spreads into lateral light, often on one side.
HABITS = {
    "Vault": replace(LIBRARY["Crown"], first=365., height=1112., spread=167.,
                     lean=25., nodes=9, compliance=.68, intent="existing-proxy"),
    "Reach": replace(LIBRARY["Crown"], seed=54027, first=359., height=922.,
                     spread=205., lean=73., nodes=8, compliance=.78, intent="existing-proxy"),
}
LOCK = 435.


def axis(h,z):
    t = max(0.,(z-LOCK)/(h.height-LOCK))
    return (4.+.63*sin(z*.031)+t*t*h.lean,
            -2.+.58*sin(z*.026)+t*(8.*sin(7.*t)+h.lean*.27),z)


def branches(h):
    for b in limbs(h):
        root = b.path[0]
        anchor = axis(h,root[2])
        light = .23*cos(b.azimuth) if h.lean>50 else -.09*cos(b.azimuth)
        path = []
        for j,p in enumerate(b.path):
            dx,dy,dz = add(p,mul(root,-1))
            u = j/(len(b.path)-1)
            if root[2]==h.first and not b.dead:
                # First limbs sweep down before returning towards the light.
                dz = -38.*sin(u*2.35) + (7. if light>0 else 16.)*u**5
            path.append(add(anchor,(dx*(1+light),dy*(1+light),dz)))
        yield replace(b,path=tuple(path),reach=b.reach*(1+light))


def shaft(m,h,nodes,lod):
    low = [-52.,0.,14.,33.,61.,106.,155.,224.,303.,LOCK]
    if lod>=2:
        low = [-52.,0.,33.,94.,222.,LOCK]
    z = sorted(set(low+[h.height]+[b.path[0][2] for b in nodes]))
    widths = []
    for height in z:
        u = max(0.,(height-LOCK)/(h.height-LOCK))
        foot = 1.-min(1.,max(0.,height)/79.)
        width = (16.7-1.6*min(1.,max(0.,height)/LOCK))*(1.-u)**.72
        widths.append(max(1.,width)+13.1*foot**2)
    tube(m,[axis(h,a) for a in z],widths,(40,20,12,8)[lod],BARK,[0.]*len(z),0,True)
    if lod==3:
        return
    # Broad collars, three exposed knuckles and buried, narrowing forks.
    r = Random(h.seed+78).uniform
    for j in range(7):
        a = j*tau/7+r(-.22,.22)
        length = r(61.,88.)
        p = [axis(h,r(26.,43.)),at(ZERO,a,22.,16.),at(ZERO,a+.06,36.,5.),
             at(ZERO,a-.09,length*.71,-4.),at(ZERO,a+.13,length,-.62*length)]
        tube(m,p,(9.,11.,8.,5.4,1.1),(10,6,4)[lod],BARK,[0.]*5)
        if not lod:
            for sign in (1.,-1.):
                fork = [p[2],at(p[2],a+.8*sign,14.,-6.),at(p[2],a+sign,31.,-40.)]
                tube(m,fork,(4.,3.,.91),5,BARK,[0.]*3)


def model(name,lod):
    if lod not in range(len(SIZES)):
        raise ValueError("unknown grove tier")
    m,h = Mesh(),HABITS[name]
    nodes = list(branches(h))
    shaft(m,h,nodes,lod)
    for b in nodes:
        r = h.radius*(.14+.31*(1.-b.path[0][2]/h.height))
        c = SILVER if b.dead else BARK
        if lod<2:
            tube(m,b.path,[r*k for k in (1.,.72,.58,.34,.12)],(8,4)[lod],
                 c,[.33*i/4 for i in range(5)],cap=b.dead)
        else:
            m.bough(b.path,r,c,.33)
        if not b.dead:
            shoots(m,h,b,lod)
    return m
