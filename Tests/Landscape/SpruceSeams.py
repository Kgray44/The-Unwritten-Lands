"""Sample actual A55 indexed main-stem sections at a 1.58 m eye plane.

Arbor 0c1d115a writes the stem first. Read only the low rings. Unscaled
local centimetres are posed once according to SpruceFrame::Basis, then the
PMC float conversion is simulated. The original proxy remains the reference.
Synthetic test poses, no body readback or assertion of visibility.
"""
from pathlib import Path
import argparse
import math
import struct

HEADER = struct.Struct("<IIQ")
VERTEX = struct.Struct("<15f")
FLOAT = struct.Struct("<f")


def f32(x):
    return FLOAT.unpack(FLOAT.pack(x))[0]


def section(path, lod, scale):
    n = (20,10,7,4)[lod]
    stride = n+1
    count = 0
    with path.open("rb") as stream:
        nv, ni, key = HEADER.unpack(stream.read(HEADER.size))
        rings = []
        while count < min(nv, 16*stride):
            ring = [VERTEX.unpack(stream.read(VERTEX.size)) for _ in range(stride)]
            count += stride
            if (math.dist(ring[0][:3],ring[-1][:3]) > .0001 or
                    any(v[2] != ring[0][2] or v[14] != 0. for v in ring)):
                raise ValueError("Unknown stem packing")
            if rings and rings[-1][0][2] >= ring[0][2]:
                raise ValueError("Unordered low stem")
            rings.append(ring)
            if ring[0][2]*scale > 158.:
                break
        if len(rings) < 2 or not rings[-2][0][2]*scale <= 158. < rings[-1][0][2]*scale:
            raise ValueError("Missing eye crossing")
        offset = (len(rings)-2)*stride
        first = (len(rings)-2)*6*n
        if first+6*n > ni:
            raise ValueError("Incomplete ring")
        stream.seek(HEADER.size+nv*VERTEX.size+first*4)
        ix = struct.unpack(f"<{6*n}I",stream.read(6*n*4))
        if min(ix)!=offset or max(ix)!=offset+2*stride-1:
            raise ValueError("Wrong triangle range")
    return key, rings[-2]+rings[-1], [i-offset for i in ix]


def trace(data, scale, yaw, cell_xy, convert):
    _,vertices,indices = data
    c,s = math.cos(yaw),math.sin(yaw)
    point = lambda x,y,z:(convert(cell_xy[0]+scale*(c*x-s*y)),
                          convert(cell_xy[1]+scale*(s*x+c*y)),convert(scale*z))
    cx,cy,_ = point(4.,-2.,0.)
    p = [point(*v[:3]) for v in vertices]
    lines = []
    for start in range(0,len(indices),3):
        a,b,d = [p[i] for i in indices[start:start+3]]
        pair = []
        for u,v in ((a,b),(b,d),(d,a)):
            if (u[2] <= 158.) == (v[2] <= 158.):
                continue
            t = (158.-u[2])/(v[2]-u[2])
            pair.append((u[0]+t*(v[0]-u[0])-cx, u[1]+t*(v[1]-u[1])-cy))
        if len(pair)==2:
            lines.append(pair)
    radii = []
    for j in range(72):
        angle = yaw+math.tau*(j+.173)/72.
        dx,dy = math.cos(angle),math.sin(angle)
        hits = []
        for (x,y),(u,v) in lines:
            a,b = dx*y-dy*x,dx*v-dy*u
            if (a<=0) == (b<=0):
                continue
            t = a/(a-b)
            r = (x+t*(u-x))*dx+(y+t*(v-y))*dy
            if r > 0:
                hits.append(r)
        if len(hits)!=1:
            raise ValueError("Missing or doubled trunk wall")
        radii.append(hits[0])
    return radii


def inspect(folder):
    peak = 0.
    drift = [0.]*3
    bands = [[] for _ in range(4)]
    pixels = [[0.]*3 for _ in range(3)]
    for tree in range(4):
        for scale in (.90,1.,1.06):
            old = key = None
            for lod in range(4):
                data = section(folder/f"{tree}_{lod}.bin",lod,scale)
                if key is not None and key != data[0]:
                    raise ValueError("Mismatched plans")
                key = data[0]
                args = (data,scale,tree*1.483, (.1 if tree%2 else 1599.9, 15.+tree*505.))
                raw = trace(*args,float)
                packed = trace(*args,f32)
                peak = max(peak,max(abs(a-b) for a,b in zip(raw,packed)))
                bands[lod].extend(x-16.*scale for x in packed)
                if old is not None:
                    jump=max(abs(a-b) for a,b in zip(old,packed))
                    drift[lod-1]=max(drift[lod-1],jump)
                    # Screen centre, nominal focal projection when walking
                    # toward the stem. Include key phase and hysteresis.
                    phase=.94+.12*(key&1023)/1023
                    for j,quality in enumerate((1.,.76,.54)):
                        limit=(490.,185.,84.)[lod-1]*1.08/(phase*quality)
                        pixels[j][lod-1]=max(pixels[j][lod-1],jump*limit/(1124.*scale))
                old = packed
    print("158 cm rays",sum(map(len,bands)),"peak packing displacement cm",round(peak,6))
    print("Exterior minus nominal proxy cm",[(round(min(v),3),round(max(v),3)) for v in bands])
    print("Adjacent tier peak cm",[round(x,3) for x in drift])
    print("Centred estimate in pixels by quality",[[round(x,3) for x in v] for v in pixels])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder",type=Path)
    inspect(parser.parse_args().folder)
