"""Windward driftwood and beach shingle, centimetres. Only additive assets."""
import math
from pathlib import Path
import random
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from Flora import Mesh, add, cross, mul, unit

# Path, radius at each joint, wood pigment. Keep every exposed cut closed.
WOOD = {
    "Crook": [
        ([(-70,12,-4),(-43,-2,2),(-12,-10,3),(13,-11,4),(47,3,1),(57,12,-3)],
         [1.4,3.1,4.3,4.8,6.3,5.], (.29,.204,.134)),
        ([(13,-11,4),(21,-15,6),(26,-19,8)], [2.8,1.8,.84], (.215,.15,.11)),
    ],
    "Splitwood": [
        ([(-46,-4,-1),(-33,-5,3),(-7,0,6),(27,4,5),(43,5,-1)],
         [5.8,7.3,8.,6.8,4.], (.205,.136,.084)),
        ([(27,6,6),(38,9,7),(53,10,6)],[3.,1.8,.33], (.395,.284,.186)),
        ([(27,3,7),(40,3,9),(46,2,10)],[2.,1.4,.35], (.31,.227,.15)),
        ([(-33,-5,3),(-37,-11,6),(-42,-17,5)],[3.6,2.3,1.3], (.14,.092,.056)),
    ],
    "Brushwood": [
        ([(-54,-18,-3),(-27,-10,1),(6,3,1),(29,6,1),(48,16,-2)],
         [2.3,2.2,1.8,1.1,.45], (.157,.108,.072)),
        ([(-27,-10,1),(-19,3,2),(-1,22,-2)],[1.6,1.3,.45], (.175,.125,.09)),
        ([(6,3,1),(19,-4,3),(45,-10,-2)],[1.6,1.,.32], (.195,.127,.083)),
        ([(29,6,1),(37,5,3),(54,4,3)],[.89,.55,.28], (.24,.18,.12)),
        ([(-16,16,-2),(9,22,1),(21,24,-2)],[1.1,.97,.45], (.31,.24,.15)),
    ],
}
# Flattened slate plates, a pair of rounded cobbles and a ribbon of finer chips.
STONES = ("SlateFans","Washstones","QuartzChips")
NAMES = tuple(WOOD)+STONES


def wood(m, branch, lod):
    path, widths, pigment = branch
    sides = 5 if lod else 10
    start = len(m.points)
    m.stem(path, widths, pigment, sides)
    for end in (0, -1):
        row = start + (0 if end == 0 else (len(path)-1)*(sides+1))
        axis = unit(add(path[end], mul(path[1 if end == 0 else -2], -1)))
        cap = m.v(path[end], axis, mul(pigment, 1.4), 0., 2.5, 0.)
        for j in range(sides):
            a = row+j
            m.faces.append((cap,a,a+1) if end == 0 else (cap,a+1,a))


def cobble(m, lod, key, x, y, w, ratio, thickness, yaw, tint, rounded):
    rand = random.Random(key).uniform
    n = 12 if rounded else 8
    rings = ((-.88,.64),(-.12,1.),(.49,.88),(.83,.54)) if rounded else ((-.85,.87),(.12,1.),(.76,.84))
    height = w*thickness
    ca, sa = math.cos(yaw), math.sin(yaw)
    rough = [rand(.87,1.09) for _ in range(n)]
    prev = None
    for z, size in rings:
        row = []
        for i in range(0,n+1,2 if lod else 1):
            angle = math.tau*i/n
            a,b = math.cos(angle), math.sin(angle)
            r = w*size*rough[i%n]
            p = (x+r*(ca*a-sa*b*ratio), y+r*(sa*a+ca*b*ratio), height*(z+.08*b))
            normal = (ca*a-sa*b/ratio, sa*a+ca*b/ratio, z/thickness)
            row.append(m.v(p,normal,mul(tint,.87+.17*z+.08*a),0.,i/n,z))
        if prev:
            m.join(prev,row)
        else:
            bottom = m.v((x,y,-height),(0.,0.,-1.),tint,0.,.5,0.)
            m.faces.extend((bottom,a,b) for a,b in zip(row,row[1:]))
        prev = row
    cap = m.v((x,y,height*(1. if rounded else .82)),(0.,0.,1.),tint,0.,.5,1.)
    m.faces.extend((a,cap,b) for a,b in zip(prev,prev[1:]))


def model(name, lod):
    m = Mesh()
    if name in WOOD:
        for branch in WOOD[name]:
            wood(m,branch,lod)
        return m
    # Same stone anchors and shapes at both levels. Decimate only the rims.
    if name == "SlateFans":
        sites = [(-15,-8,13),(-8,6,11),(11,11,8),(13,-5,7),(24,-9,5)]
        tint,ratio,thick = (.103,.119,.13),.48,.29
    elif name == "Washstones":
        sites = [(-9,3,15),(14,-6,8),(10,9,4)]
        tint,ratio,thick = (.18,.155,.138),.78,.53
    elif name == "QuartzChips":
        sites = [(-25,5,5),(-16,9,3),(-16,0,4),(-6,-1,5),(4,3,4),(7,-6,6),
                 (18,-5,3),(26,-9,4),(14,1,3),(-5,8,3)]
        tint,ratio,thick = (.315,.27,.214),.68,.48
    else:
        raise ValueError(name)
    r = random.Random(424+STONES.index(name)).uniform
    for j,(x,y,w) in enumerate(sites):
        cobble(m,lod,j,x,y,w,ratio,thick,r(-.51,.48),mul(tint,r(.63,1.14)),name=="Washstones")
    return m


def author():
    import unreal as u
    if "-LandscapeAuthor" in u.SystemLibrary.get_command_line():
        raise RuntimeError("Use the separate beach author entry")
    import Author as lib
    materials = [lib.E.load_asset(lib.ROOT+"/"+s) for s in ("M_Woodland","M_LittoralBeds")]
    lib.require(all(isinstance(m,u.Material) for m in materials),"original beach materials")
    for name in NAMES:
        lib.require(not lib.E.does_asset_exist(lib.ROOT+"/SM_"+name),"existing mesh "+name)
    for name in NAMES:
        lib.asset(name,materials[int(name in STONES)])
    u.log("BEACH_NATIVE PASS meshes=6 levels=12")


if __name__=="__main__":
    import os
    import unreal
    if not os.environ.get("UNWRITTEN_REVIEW_YIELD") or not {"-BeachAuthor","-unattended","-RenderOffscreen"} <= set(unreal.SystemLibrary.get_command_line().split()):
        raise RuntimeError("Private authoring lease required")
    author()
