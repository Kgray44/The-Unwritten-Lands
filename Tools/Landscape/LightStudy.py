"""Screen the recorded sightlines for a possible primary bow. No graphics.

The island sun component points down along (-elevation, yaw). This is the
antisolar axis. We sample the 42-degree outer band above a level horizon.
A positive field-of-view test cannot establish droplets or illumination.
"""
import argparse
from math import cos, sin, radians, tan, isfinite
from pathlib import Path

import Compare as cmp


def basis(pitch,yaw,roll=0.):
    p,y,r=map(radians,(pitch,yaw,roll))
    front=(cos(p)*cos(y),cos(p)*sin(y),sin(p))
    side=(-sin(y),cos(y),0.)
    top=(-sin(p)*cos(y),-sin(p)*sin(y),cos(p))
    return (front, tuple(x*cos(r)-y*sin(r) for x,y in zip(side,top)),
            tuple(x*sin(r)+y*cos(r) for x,y in zip(side,top)))


def sightline(view,horizontal,aspect,elevation,yaw,light):
    if not all(map(isfinite,(*view,horizontal,aspect,elevation,yaw,light))) or \
            not 0.<horizontal<180. or aspect<=0.:
        raise ValueError("unusable projection")
    if not 0.<elevation<42. or light<=0.:
        return 0
    a,b,c=basis(-elevation,yaw)
    camera=basis(*view)
    horiz=tan(radians(horizontal*.5))
    vert=horiz/aspect
    cone=radians(42.)
    visible=0
    for phase in range(-90,91):
        t=radians(phase)
        ray=tuple(x*cos(cone)+sin(cone)*(y*sin(t)+z*cos(t)) for x,y,z in zip(a,b,c))
        if ray[2]<=0:
            continue
        d,u,v=(sum(x*y for x,y in zip(ray,axis)) for axis in camera)
        if d>0. and abs(u)<=d*horiz and abs(v)<=d*vert:
            visible+=1
    return visible


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("log", type=Path)
    ap.add_argument("aspect", type=float)
    ap.add_argument("--film",action="store_true")
    ap.add_argument("--valley",action="store_true")
    args=ap.parse_args()
    frames=cmp.read(args.log,1,args.film,args.valley)
    for k in (cmp.FORD if args.valley else cmp.STILLS[-5:]):
        row=frames[k]
        n=sightline(cmp.vector(row[4]),float(row[5]),args.aspect,*map(float,row[17:20]))
        print(k,row[8],"outer arc samples in frustum",n,"rain at walker",row[9])
    print("Unknown terrain, cloud shadow and sunlit rain along the ray. No rainbow rendered.")
