"""Optional original close forms for the two flowering meadow clusters.

Dimensions in centimetres. Each level keeps the same six stems, flower
attachments, pigment, facing and bend weight. No edits to existing assets.
"""
from math import cos, sin, tau
from random import Random

from Flora import LEAF, Mesh, UP, ZERO, add, at, cross, mix, mul, unit

SLOTS={"Rosebay":"Fireweed", "Milfoil":"Yarrow"}
LEVELS=(1.,.15,.055)


def petal_uv(x,y):
    # A continuous patch between veins of the existing woodland material.
    # Keep the whole affine triangle away from both the midrib and lateral
    # lines. Retain a two-dimensional chart for the editor's tangent build.
    u=.137+.09*x
    return u,(5.09+2.1*(.5-u)+.068*y)/12.


def crown(m,center,normal,radius,angle,tint,flex,pink,lod):
    # An oblique cup with a warm throat. The outer lobes wrap around
    # the same centre through the coarser representations.
    right=unit(cross(normal,UP))
    forward=cross(normal,right)
    lobes=4 if pink else 5
    n=(lobes*3,lobes*2,4)[lod]
    spread=((1.07,1.20,1.11) if pink else (1.07,1.16,1.225))[lod]
    heart=m.v(center,normal,(.56,.25,.045) if not pink else (.44,.052,.151),flex,*petal_uv(0.,0.))
    ring=[]
    for i in range(n):
        a=angle+tau*i/n
        t=0. if lod==2 else (1. if i%(3-lod)==0 else 0.)
        span=(spread-(.5 if pink else .3)*t)*radius
        d=add(mul(right,cos(a)),mul(forward,sin(a)))
        curl=.26+.075*cos(a*2.)+.09*t
        p=add(center,add(mul(d,span),mul(normal,curl*radius)))
        color=mul(tint,.91+.07*sin(7.*a)+.10*t)
        ring.append(m.v(p,add(normal,mul(d,-.21)),color,flex,*petal_uv(cos(a),sin(a))))
    for i,k in enumerate(ring):
        m.faces.append((heart,k,ring[i-1]))


def model(name,lod=0):
    if name not in SLOTS or lod not in range(len(LEVELS)):
        raise ValueError("Unknown flower or level")
    pink=name=="Rosebay"
    m=Mesh()
    r=Random(612 if pink else 613).uniform
    for k in range(6):
        a=k*2.4+r(-.18,.18)
        base=at(ZERO,a,r(2.,18.),-7.)
        length=(104. if pink else 78.)*r(.71,1.16)
        top=at(base,a,r(1.,16.),length)
        hue=r(.73,1.)
        color=mul((.794,.113,.36) if pink else (.798,.734,.62),hue)
        bend=r(.34,.48)
        m.stem([base,top],[.52,.14],(.101,.18,.035),3,bend)
        for j in range(9):
            t=.114+.061*j
            q=mix(base,top,t)
            b=j*2.4+a
            end=at(q,b,r(10.,19.)*(1.18-.62*t),r(2.,8.))
            if lod==2 and j%2:
                continue
            m.leaf(q,end,b,(1.55 if pink else 2.)*(1.48 if lod==2 else 1.),
                   2.65,mul(LEAF,.79+.61*t),bend*t+.22,coarse=True,base=bend*t,distant=lod==2)

        # Rosebay opens from the base of each spike. Milfoil has short
        # radial pedicels placing its small creamy disks in a level spray.
        for j in range(10 if pink else 7):
            b=a+j*2.4
            t=1.-(2.43*j if pink else 5.7)/length
            q=mix(base,top,t)
            if pink:
                size=.46+1.77*min(1.,j/4.)*r(.81,1.07)
                reach=.24+.41*j
                normal=unit(at(ZERO,b,1.,.35+1.9/(1.+j)))
            else:
                size=2.07*r(.81,1.09)
                reach=5.1 if j else .27
                normal=unit(at(ZERO,b,.17,1.))
            center=at(q,b,reach,r(.49,1.91) if pink else r(5.4,6.2))
            # The bend value on both sides of the attachment is shared.
            side=at(ZERO,b+tau*.25,.21 if lod<2 else .29,0.)
            joint=[m.v(add(q,mul(side,sign)),UP,LEAF,t*bend,.5+.3*sign,0.) for sign in (-1.,1.)]
            tip=m.v(center,UP,LEAF,t*bend,.5,1.)
            m.faces.append((*joint,tip))
            crown(m,center,normal,size,b,color,t*bend,pink,lod)
    return m
