"""A1D. Alternate foot and retained dead wood. Reuse A1C foliage, textures and MIs.

All dimensions are cm in the unmoved stock pivot frame. This module never
writes a placement, changes a query body or mutates a previous recipe.
"""
from dataclasses import dataclass
from math import atan2, cos, exp, sin, tau
from random import Random

from Needle import HABITS, SIZES, PADDING, ROOT, Mesh, limbs, shoots
from Spruce import (BARK, SILVER, ZERO, at, add, mix, mul, unit, cross,
                    trunk, tube, bole)


@dataclass(frozen=True)
class Root:
    angle: float
    strength: float
    path: tuple
    forks: tuple


def roots(h):
    # Preserve C's buried terminal centres including the lateral forks.
    source=Random(h.seed+127).uniform
    strengths=[1.,.39,.74,.28,.85,.49,.56]
    Random(h.seed+193).shuffle(strengths)
    for i,w in enumerate(strengths):
        a=i*tau/7+source(-.18,.18)
        length=source(68.,114.)
        source(26.,48.)  # legacy shoulder draw
        p=at(ZERO,a+.08,34.,6.)
        q=at(ZERO,a-.07,length*.61,source(-3.,4.))
        r=Random(h.seed+113*i).uniform
        twist=r(-.19,.19)
        # Tuck the shoulder beneath the flare, then wind towards the original
        # outer knuckle. The small roots surface lower on the bank.
        path=(at(trunk(h,21.),a,7.,-11.+11.*w),
              at(trunk(h,12.),a+twist,17.,-8.+7.*w),
              at(p,a,0.,-9.+7.*w),at(q,a,0.,-6.+4.*w),
              at(ZERO,a+.13,length*.82,-12.),at(ZERO,a+.12,length,-length*.68))
        forks=tuple(at(base,a+sign*.65,34.,-42.) for sign,base in ((-1,p),(1,q)))
        yield Root(a,w,path,forks)


def collar(m,h,lod,feet):
    # Keep the exact original shaft rings and cap. Replace only the lower
    # rings with a connected fluted skin. Derive its normals from both
    # neighbouring arcs so the flare carries light into the buttresses.
    original=Mesh()
    bole(original,h,lod)
    n=(48,19,10)[lod]
    start=(4 if lod<2 else 2)*(n+1)
    end=next(i for i,uv in enumerate(original.uv) if uv[0]>=2.)
    heights=((-56.,-19.,-8.,0.,6.,14.,23.,32.,43.),
             (-56.,-15.,0.,9.,22.,36.),(-56.,0.,19.))[lod]
    rows=[]
    for z in heights:
        row=[]
        for j in range(n):
            a=tau*j/n
            edge=max(0.,1.-max(z,0.)/56.)
            flutes=0.
            for foot in feet:
                # Irregular buttresses taper individually towards the stem.
                d=a-foot.angle-.06*sin(.082*z+foot.angle)
                flutes+=foot.strength*exp((cos(d)-1.)*(15.+10.*edge))
            ridges=.59*sin(7.*a+.03*z)+.32*sin(13.*a+.07*z+h.seed)
            r=16.36+ridges+edge**1.7*(5.2+14.*flutes)
            if z<0.:
                r=min(35.5,r+.058*abs(z))
            row.append(at(trunk(h,z),a,r,0.))
        rows.append(row)
    rows.append(original.points[start:start+n])
    last=None
    for i,z in enumerate(heights):
        ring=[]
        for j in range(n+1):
            a=tau*(j%n)/n
            p=rows[i][j%n]
            tangent=add(rows[i][(j+1)%n],mul(rows[i][(j-1)%n],-1.))
            rise=add(rows[i+1][j%n],mul(rows[max(0,i-1)][j%n],-1.))
            normal=unit(cross(tangent,rise))
            shade=.74+.16*sin(7.*a+.053*z)+.085*cos(11.*a+.095*z+h.seed)
            shade*=.79+.21*max(0.,min(1.,(z+3.)/34.))
            ring.append(m.v(p,normal,mul(BARK,shade),0.,j/n,
                            original.uv[start+j][1]+.01*(z-56.)))
        if last:
            m.join(last,ring)
        last=ring
    offset=len(m.points)-start
    for attr in ("points","uv","normals","colors"):
        getattr(m,attr).extend(getattr(original,attr)[start:end])
    m.join(last,list(range(start+offset,start+offset+n+1)))
    for face in original.faces:
        if min(face)>=start and max(face)<end:
            m.faces.append(tuple(i+offset for i in face))


def filaments(m,foot,lod):
    a,w,path=foot.angle,foot.strength,foot.path
    tint=mul(BARK,.54+.28*w)
    k=.47+.53*w
    width=[r*k for r in (7.1,7.6,4.9,3.2,2.,.7)]
    # Cut the elbows back on the close and middle tiers. Retain the last
    # segment below ground and every terminal point on the close tier.
    if lod<2:
        curve,radii=[path[0]],[width[0]]
        for j in range(1,5):
            for t in (-.28,.28):
                other=j+(1 if t>0 else -1)
                curve.append(mix(path[j],path[other],abs(t)))
                radii.append(.72*width[j]+.28*width[other])
        path=(*curve,path[-1])
        width=radii+[width[-1]]
    tube(m,path,width,(8,5,4)[lod],tint,[0.]*len(path),0)
    if lod==0:
        for j,tip in enumerate(foot.forks):
            base=mix(path[3+2*j],path[4+2*j],.5)
            mid=mix(base,tip,.37)
            bend=at(mid,a+(1 if j else -1)*.92,3.,10.)
            # Keep the old fork centre. On steep slopes that station can
            # be airborne. Continue in the same XY into the soil.
            tube(m,(base,bend,tip,add(tip,(0.,0.,-18.))),
                 (2.8*k,1.63*k,.85,.29),5,mul(tint,.91),[0.]*4,0)


def deadwood(m,h,b,lod):
    # Whorls are unchanged. Vary how far a suppressed limb weathered back.
    # Most lower attachments leave a dark collar and a fractured peg.
    root=b.path[0]
    a=atan2(b.path[1][1]-root[1],b.path[1][0]-root[0])
    r=Random(b.seed+431).uniform
    stem=16.*(1.-(root[2]/h.height)**1.46)+.6
    long=b.length>52. and r(0.,1.)<.36
    if lod>=1 and not long:
        return
    pitch=r(-.33,.16)
    width=r(1.5,2.7)
    extent=min(b.length-stem,r(25.,57.)) if long else r(1.7,9.5)
    base=at(root,a,stem-5.,-.9)
    ridge=at(root,a,stem+.65,0.)
    split=at(ridge,a+r(-.21,.21),extent*.54,extent*.51*pitch)
    tip=at(split,a+r(-.29,.29),extent*.46,extent*.49*pitch+r(-.13,.13)*extent)
    tint=mul(SILVER,r(.34,.58))
    if lod==2:
        # A three-sided taper keeps the long hanger in silhouette from
        # either side without returning to a flat strip at the transition.
        tube(m,[base,tip],[width,.13],3,tint,[0.,0.],0)
        return
    sides=5 if lod==0 else 3
    tube(m,[base,ridge,split,tip],[width*1.34,width,width*.54,width*(.17 if long else .45)],
         sides,tint,[0.]*4,0)
    # Split the end-grain normal from the bark along the dry fracture.
    normal=unit(add(tip,mul(split,-1.)))
    edge=[]
    for j,p in enumerate(m.points[-sides-1:]):
        t=tau*(j%sides)/sides
        edge.append(m.v(p,normal,mul(tint,1.26+.18*sin(t*2)),0.,
                        2.5+.43*cos(t),.5+.43*sin(t)))
    core=m.v(add(tip,mul(normal,-.08*width)),normal,(.143,.072,.029),0.,2.5,.5)
    m.faces.extend((u,core,v) for u,v in zip(edge,edge[1:]))
    if long and lod==0:
        side=a+r(.68,1.23)*(1. if b.seed%2 else -1.)
        knee=at(split,side,.17*extent,r(-3.,3.))
        tube(m,[split,knee,at(knee,side+.31,.13*extent,2.)],[.63,.42,.10],
             3,mul(tint,.8),[0.]*3,0)


def model(name,lod):
    if lod not in range(len(SIZES)):
        raise ValueError("unknown root tier")
    h=HABITS[name]
    m=Mesh()
    if lod==3:
        bole(m,h,lod)
    else:
        feet=list(roots(h))
        collar(m,h,lod,feet)
        for foot in feet:
            filaments(m,foot,lod)
    for b in limbs(h):
        if b.dead and b.path[0][2]<=435.:
            if lod<3:
                deadwood(m,h,b,lod)
            continue
        if b.dead and lod==3:
            continue
        if lod==0:
            radius=1.12+b.length*.012
            tube(m,b.path,[radius*x for x in (1.,.73,.46,.27,.12)],5,
                 SILVER if b.dead else BARK,[0.,.12,.24,.36,.48],cap=b.dead)
        elif lod<3:
            m.bough(b.path,1.65+b.length*.012,SILVER if b.dead else BARK,.48)
        if not b.dead:
            shoots(m,b,lod)
    return m
