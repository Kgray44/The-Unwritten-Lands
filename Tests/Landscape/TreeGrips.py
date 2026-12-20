"""Arithmetic witness for MixedFrame::Observe on Arbor dumps, no UE readback.

Fixtures span negative ownership boundaries, full height and scale limits.
Measures the error term used by V3 Registered::Fits in island metres.
"""
import argparse
import math
from pathlib import Path
import struct

F = struct.Struct("<f")
VERTEX = struct.Struct("<15f")
HEADER = struct.Struct("<IIQ")


def single(x):
    return F.unpack(F.pack(x))[0]


def sub(a,b):
    return tuple(u-v for u,v in zip(a,b))


def mul(a,k):
    return tuple(v*k for v in a)


def observe(local,measured):
    start,p,q,h = measured
    u,v = sub(local[1],local[0]),sub(local[2],local[0])
    m,w = sub(p,start),sub(q,start)
    det = u[0]*v[1]-u[1]*v[0]
    if not abs(det)>400.:
        raise ValueError("ill-conditioned grip")
    x = mul(sub(mul(m,v[1]),mul(w,u[1])),1./det)
    y = mul(sub(mul(w,u[0]),mul(m,v[0])),1./det)
    z = mul(sub(h,start),1./72.)
    root = sub(sub(sub(start,mul(x,20.)),mul(y,-2.)),mul(z,56.))
    return mul(root,.01),x,y,z


def grips(path,lod):
    n = (20,10,7,4)[lod]
    samples = []
    with path.open("rb") as fp:
        nv,ni,key = HEADER.unpack(fp.read(HEADER.size))
        if not nv>=8*(n+1) or not ni or not key:
            raise ValueError("mesh receipt")
        for ring,j in ((4,0),(4,n//3),(4,2*n//3),(7,0)):
            fp.seek(HEADER.size+VERTEX.size*(ring*(n+1)+j))
            v = VERTEX.unpack(fp.read(VERTEX.size))
            a = math.tau*j/n
            goal = (4.+16.*math.cos(a),-2.+16.*math.sin(a),56. if ring==4 else 128.)
            if not math.dist(v[:3],goal)<.0001 or v[14]!=0.:
                raise ValueError(f"wrong shaft in {path.name}")
            samples.append(v[:3])
    return samples


def run(directory,height,crown):
    worst = [0.,0.]
    cases = shifts = turns = 0
    for k in range(16):
        for lod in (range(4) if k<4 else (1,)):
            samples = grips(directory/f"{k}_{lod}.bin",lod)
            for tx,ty,tz in ((-1023.99,-.001,511.95),(-.001,0.,-511.84),
                             (15.999999,-16.000001,130.61),(1005.2,1012.25,1.33)):
                cx,cy = 16*math.floor(tx/16),16*math.floor(ty/16)
                for deg in (0.,43.123,179.99,237.7,359.96):
                    angle = math.radians(deg)
                    for scale in (.90,.9715,1.06):
                        a,b = scale*math.cos(angle),scale*math.sin(angle)
                        def pose(x,y,z):
                            return (100*(tx-cx)+a*x-b*y,100*(ty-cy)+b*x+a*y,100*tz+scale*z)
                        def error(frame):
                            r,x,y,z = frame
                            return (math.dist(r,(tx,ty,tz))+
                                    crown*(math.dist(x,(a,b,0.))+math.dist(y,(-b,a,0.)))+
                                    height*math.dist(z,(0.,0.,scale)))
                        for i,cast in enumerate((float,single)):
                            positions = [sub(tuple(map(cast,pose(*sample))),(-100*cx,-100*cy,0.))
                                         for sample in samples]
                            err = error(observe(samples,positions))
                            if not err<=.002:
                                raise ValueError(f"over 2 mm at {tx},{ty},{tz}")
                            worst[i] = max(worst[i],err)
                            cases += 1
                            shifts += int(error(observe(samples,[sub(p,(.3,0.,0.)) for p in positions]))>.002)
                            positions[1],positions[2] = positions[2],positions[1]
                            turns += int(error(observe(samples,positions))>.002)
    if shifts!=cases or turns!=cases:
        raise ValueError("undetected corruption")
    print("poses",cases,"peak-mm",*(round(v*1000,8) for v in worst),
          "shift-3mm-veto",shifts,"reflection-veto",turns)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory",type=Path)
    parser.add_argument("--maple",action="store_true")
    args = parser.parse_args()
    run(args.directory,11.95 if args.maple else 11.24,4.40 if args.maple else 2.91)
