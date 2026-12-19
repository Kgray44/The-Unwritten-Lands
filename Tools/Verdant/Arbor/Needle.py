"""A1 follow-up for the unmodified B transforms. No camera-dependent choices."""
from dataclasses import replace
from math import cos, sin
from random import Random

from Spruce import (HABITS, ROOT, PADDING, BARK, SILVER, TWIG, Mesh, at, mix,
                    add, mul, cross, UP, unit, along, tube, brush, bole, skeleton)

SIZES = [1.,.66,.225,.072]
SPRUCE = (.038,.076,.049)


def limbs(h):
    for b in skeleton(h):
        if b.dead:
            yield b
            continue
        # Competition suppresses long horizontal branches below the crown.
        # The same skeleton is used in every tier, including the distant fans.
        low = min(p[2] for p in b.path)
        f = max(0.,min(1.,(low-254.)/136.))
        ratio = .34+.66*f*f*(3.-2.*f)
        path = tuple(mix(b.path[0],p,ratio) for p in b.path)
        yield replace(b,path=path,length=b.length*ratio)


def spray(m,p,q,roll,width,variant,color,hinge,flex,lod,elbow=None):
    direction = unit(add(q,mul(p,-1)))
    side = unit(cross(UP,direction))
    right = add(mul(side,cos(roll)),mul(cross(direction,side),sin(roll)))
    n = cross(direction,right)
    rows = ((0.,0.),(.14,.88),(.77,.84),(1.,0.)) if lod<=1 else ((0.,0.),(.46,1.22),(1.,0.))
    last = None
    for t,extent in rows:
        center = elbow if elbow and extent else mix(p,q,t)
        row = []
        for d in ((0,) if not extent else (-1,0,1) if lod==0 else (-1,1)):
            v = add(center,mul(right,d*extent*width))
            if not lod:
                v = add(v,mul(n,-.29*abs(d)*extent*width))
            normal = add(add(n,mul(right,d*.37)),mul(UP,.43))
            # Only narrow the UV footprint in the rooted and terminal gaps.
            # The distant fan merges the terminal growth into a wider lobe.
            uv_t = (.1 if t==.14 else .84 if t==.77 else t)
            row.append(m.v(v,normal,mul(color,.69+.42*t+.045*d),
                           hinge+(flex-hinge)*t,6.5+2*variant+.5*d,uv_t))
        if last:
            if len(last)==1:
                m.faces.extend((last[0],b,a) for a,b in zip(row,row[1:]))
            elif len(row)==1:
                m.faces.extend((a,b,row[0]) for a,b in zip(last,last[1:]))
            else:
                for a,b,c,d in zip(last,last[1:],row,row[1:]):
                    m.faces.extend(((a,b,c),(b,d,c)))
        last = row


def shoots(m,b,lod):
    r = Random(b.seed+0x3123).uniform
    path,a,span = b.path,b.angle,b.length
    count = 2*int(3+span/37)
    tint = mul(SPRUCE,r(.77,1.19)*(.85+.28*b.light))
    if lod==3:
        for sign in (-1,1):
            q = at(path[-1],a+.64*sign,span*.19,span*.02)
            elbow = at(path[2],a+sign*1.35,span*.11,-span*.06)
            spray(m,path[0],q,.61*sign,span*.225,int(sign>0),tint,0.,.78,2,elbow)
        return
    for i in range(count+1):
        terminal = i==count
        t = 1. if terminal else .13+.79*(i+r(.05,.91))/count
        p = along(path,t)
        rot = a if terminal else a+(-1 if i%2 else 1)*r(.65,1.37)
        length = span*r(.17,.28) if terminal else span*r(.29,.57)*(1-.48*t)
        lift = length*(r(-.04,.45) if terminal else r(-.72,.06)+.29*b.light)
        q = at(p,rot,length,lift)
        roll = r(-1.12,1.12)
        hue = mul(tint,r(.76,1.16))
        hinge = .48*t
        bend = hinge+.27
        if lod==2 and not terminal and i%4>=2:
            continue
        width = min(19.,length*.28)*(1.,1.05,1.58)[lod]
        spray(m,p,q,roll,width,(b.seed+i)%2,hue,hinge,bend,lod)
        if lod==0:
            if length>16 and q[2]<345. and (terminal or i%4==1):
                tube(m,[p,q],(.47,.105),3,TWIG,(hinge,bend))
                brush(m,p,q,hinge,bend,hue,b.seed+i)
            if b.light>.52 and i==1 and b.seed%3==0:
                anchor = mix(p,q,.68)
                tube(m,[at(anchor,0,0,-z) for z in (0.,.6,1.7,3.,3.8)],
                     (.19,.84,1.08,.78,.12),7,TWIG,[hinge+.68*.27]*5,4,True)


def model(name,lod):
    if lod not in range(len(SIZES)):
        raise ValueError("unknown conifer tier")
    m,h = Mesh(),HABITS[name]
    bole(m,h,lod)
    for b in limbs(h):
        if lod==3 and b.dead:
            continue
        if not lod:
            radius = 1.12+b.length*.012
            tube(m,b.path,[radius*x for x in (1.,.73,.46,.27,.12)],5,
                 SILVER if b.dead else BARK,[0.,.12,.24,.36,.48],cap=b.dead)
        elif lod<3:
            m.bough(b.path,1.65+b.length*.012,SILVER if b.dead else BARK,.48)
        if not b.dead:
            shoots(m,b,lod)
    return m
