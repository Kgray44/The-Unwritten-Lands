"""Read Arbor A55 binary samples, no Unreal or generator invocation.

Numerical packing and section payloads only. Half precision is a conservative
UV path. No inference about GPU timing, visibility, shader or shipping LODs.
"""
import argparse
import math
from pathlib import Path
import struct

HEADER = struct.Struct("<IIQ")
VERTEX = struct.Struct("<15f")
HALF = struct.Struct("<e")


def half(x):
    return HALF.unpack(HALF.pack(x))[0]


def inspect(folder):
    keys = {}
    errors = [0.] * 4
    rows = {}
    for tree in range(16):
        for tier in (range(4) if tree < 4 else [1]):
            path = folder / f"{tree}_{tier}.bin"
            with path.open("rb") as f:
                count, indices, key = HEADER.unpack(f.read(HEADER.size))
                if (not key or keys.setdefault(tree, key) != key or
                        not 0 < count <= (24000, 8000, 3200, 900)[tier] or
                        not 0 < indices <= (72000, 24000, 9600, 2700)[tier] or indices % 3 or
                        path.stat().st_size != HEADER.size+count*VERTEX.size+4*indices):
                    raise ValueError(f"Invalid tier {path.name}")
                sample = min(count, 65)
                for i in range(sample):
                    f.seek(HEADER.size+i*(count-1)//(sample-1)*VERTEX.size)
                    x,y,z,nx,ny,nz,tx,ty,tz,u,v,r,g,b,a = VERTEX.unpack(f.read(VERTEX.size))
                    if not (abs(math.hypot(nx,ny,nz)-1.) < .0049 and abs(math.hypot(tx,ty,tz)-1.) < .0049
                            and abs(nx*tx+ny*ty+nz*tz) < .01 and math.hypot(x,y) <= 291.01
                            and -85.01 <= z <= 1124.01 and abs(u) < 65504 and abs(v) < 65504 and
                            all(0. <= c <= 1. for c in (r,g,b,a))):
                        raise ValueError(f"Invalid vertex {path.name} index sample {i}")
                    # Different test poses exercise both signs and ±pi.
                    angle = math.pi*(i/32.-1.)
                    scale = .90+.16*i/64.
                    phase = ((key >> 32) & 1023)/1024
                    if half(phase) != phase:
                        raise ValueError("Inexact phase")
                    def offset(px,py,pz,yaw,k):
                        c,s = math.cos(yaw),math.sin(yaw)
                        return k*(px*c-py*s),k*(px*s+py*c),k*pz
                    # If the shader infers the root by undoing the pose,
                    # bound its error against the full precision transform.
                    root_error = math.dist(offset(x,y,z,angle,scale),
                                           offset(*map(half,(x,y,z,angle,scale))))
                    metrics = math.hypot(x-half(x), y-half(y)), abs(z-half(z)), root_error, abs(a-round(255*a)/255.)
                    errors = [max(a,b) for a,b in zip(errors,metrics)]
                rows.setdefault(tier, []).append((count, indices, sample))
    if len(set(keys.values())) != len(keys):
        raise ValueError("Reused key in Arbor sample")
    print(len(keys), "distinct plans. Tier, trees, vertices, indices, vertex samples, packed bytes at 40+4")
    for tier, records in rows.items():
        nv, ni, ns = (sum(c) for c in zip(*records))
        print(tier, len(records), nv, ni, ns, nv*40+ni*4)
    print("Sample maxima in cm XY, Z, inferred root, then normalized flex", *[round(v,6) for v in errors])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    inspect(parser.parse_args().folder)
