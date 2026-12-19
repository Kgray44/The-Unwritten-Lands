"""Read-only transfer check on frozen paths. No station enters placement.

Run after the solver. Original transforms or proposal CSVs are nominal.
This test never certifies a walk, a packed pose, or an actual game body.
"""
import argparse
from collections import defaultdict
import csv
import math
from pathlib import Path
import struct

WORLDS = {
    "Wildwood": ("845b1ddb","7a44f0a524e30890",{0:304,1:448}),
    "Corrie": ("996ef6ce","e42f6a24afc9ca47",{1:228}),
    "Ridge": ("cdc194a5","e9206c1404374d35",{0:508,1:560})}
BODIES={101,102,103,202,203,302}
SWEEP=.44
# Pair budget from PlantContact. The nominal footprint is expanded even
# when a neighbour has not been packed into a component yet.
PADDING=.024


def rows(path):
    with path.open(newline="") as f:
        return list(csv.DictReader(f))


def north_arm(stations):
    """Independent V5 a7c92410 North arm. No invented headings or shade."""
    digest,stamp,_=WORLDS["Wildwood"]
    tape=[r for r in stations if r["Digest"]==digest and r["Survey"]=="0"]
    assert len(tape)==77 and all(
        r["Snapshot"]==stamp and int(r["Index"])==i and r["V15"]=="V15"
        for i,r in enumerate(tape))
    points=[(float(r["X"]),float(r["Y"]),float(r["GroundM"])) for r in tape]
    assert points[64:67]==[(72.,36.,31.58),(76.,36.,33.31),(80.,36.,34.92)]
    assert [i for i,r in enumerate(tape) if r["Station"]]==[0,12,28,45,76]
    branch=[(72.,40.,33.57),(76.,40.,35.32),(80.,40.,37.)]
    north=points[:65]+branch+points[66:]
    assert len(north)==79 and all(math.dist(a[:2],b[:2])==4. for a,b in zip(north,north[1:]))
    return north


def paths(world,stations):
    digest,stamp,lengths=WORLDS[world]
    groups=defaultdict(list)
    for r in stations:
        if r["Digest"]!=digest:
            continue
        assert r["V15"]=="V15" and r["Snapshot"]==stamp
        group=groups[int(r["Survey"])]
        assert len(group)==int(r["Index"])
        group.append((float(r["X"]),float(r["Y"])))
    assert groups.keys()==lengths.keys()
    for survey,route in groups.items():
        assert 4*(len(route)-1)==lengths[survey]
        assert all(math.dist(a,b)==4. for a,b in zip(route,route[1:]))
        yield "V15-"+str(survey),route
    if world=="Wildwood":
        # A different arm, never pooled with the 517 original vertices.
        yield "V15-0-side1",[p[:2] for p in north_arm(stations)]
    yield "approach",[(0.,0.),(68.,0.)]
    yield "resume",[(47.718,3.463),(56.558,3.463)]


def check_parents(stand,world):
    sig=14695981039346656037
    last=0
    for r in stand:
        identity,form=int(r["Id"]),int(r["Form"])
        assert identity>last and int(r["Body"])==(form in BODIES)
        last=identity
        for word in (identity,form,*(struct.unpack("<Q",struct.pack("<d",float(r[k])))[0]
                                     for k in ("X","Y","Z","Scale","Yaw"))):
            sig=((sig^word)*1099511628211)&((1<<64)-1)
    assert f"{sig:016x}"==WORLDS[world][1]


def volumes(stand,soft=False):
    seen=set()
    for r in stand:
        code=int(r["Form"])
        key=int(r["Id"])
        assert key not in seen
        seen.add(key)
        x,y=float(r["X"]),float(r["Y"])
        if soft:
            # Entire swept cylinder. A foliage encounter is not a blocker.
            radius=float(r["Crown"])
        else:
            if code not in BODIES:
                assert code in (201,301)
                continue
            a,s=math.radians(float(r["Yaw"])),float(r["Scale"])
            # Stand.h centre (.04, -.02, 1.99). Discarding Z makes this
            # conservative on a steep slope and avoids interpolating height.
            x+=s*(.04*math.cos(a)+.02*math.sin(a))
            y+=s*(.04*math.sin(a)-.02*math.cos(a))
            radius=.16*s
        assert math.isfinite(x+y) and 0.<radius<2.
        yield x,y,radius+SWEEP+PADDING,key


def bins(discs):
    out=defaultdict(list)
    for x,y,r,key in discs:
        out[math.floor(x/8.),math.floor(y/8.)].append((x,y,r,key))
    return out


def segment(a,b,index):
    x,y=a
    length=math.dist(a,b)
    assert length>0.
    dx,dy=(b[0]-x)/length,(b[1]-y)/length
    # Censor the nearest margin at 5 m. The halo includes every complete
    # disc up to that margin, even at an integer grid boundary.
    def cells(start,end):
        return range(math.floor((min(start,end)-8.)/8.),
                     math.floor((max(start,end)+8.)/8.)+1)
    best=(5.,0)
    covers=[]
    for i in cells(x,b[0]):
        for j in cells(y,b[1]):
            for u,v,r,key in index.get((i,j),()):
                along=(u-x)*dx+(v-y)*dy
                across=(u-x)*dy-(v-y)*dx
                distance=math.hypot(across,max(0.,-along,along-length))
                best=min(best,(distance-r,key))
                if distance<=r:
                    span=math.sqrt(max(0.,r*r-across*across))
                    covers.append((max(0.,along-span),min(length,along+span)))
    return length,best,covers


def walk(route,index):
    best=(5.,0)
    start=0.
    end=covered=longest=0.
    for a,b in zip(route,route[1:]):
        length,gap,hits=segment(a,b,index)
        best=min(best,gap)
        for left,right in sorted(hits):
            left+=start
            right+=start
            longest=max(longest,left-end)
            covered+=max(0.,right-max(end,left))
            end=max(end,right)
        start+=length
    return best[1],best[0],covered,max(longest,start-end)


def test():
    # Both solids overlap in the interval [4,5]. A short version confined
    # to endpoints would miss the entire crossing.
    idx=bins([(4.,0.,1.,1),(5.,0.,1.,2)])
    path=[(0.,0.),(4.,0.),(9.,0.)]
    assert walk(path,idx)==walk(path[::-1],idx)==(1,-1.,3.,3.)
    assert walk(path,bins([(4.,1.,1.,3)]))==(3,0.,0.,5.)
    assert walk(path,bins([]))==(0,5.,0.,9.)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("controls",type=Path)
    parser.add_argument("stations",type=Path)
    trial=parser.add_mutually_exclusive_group()
    trial.add_argument("--bank",type=Path)
    trial.add_argument("--lineage",type=Path)
    trial.add_argument("--recruits",type=Path)
    args=parser.parse_args()
    test()
    stations=rows(args.stations)
    print("world,route,arm,type,nearestId,marginCapped5m,overlapM,longestFreeM")
    for world in WORLDS:
        if args.lineage and world!="Ridge":
            continue
        stand=rows(args.controls/(world+"Mixed.csv"))
        check_parents(stand,world)
        cases=[("control",stand,False)]
        if args.bank:
            combined=stand+rows(args.bank/(world+"Bank.csv"))
            cases.append(("bank",combined,False))
            cases.append(("plusA51",combined+rows(args.bank/(world+"Escarpment.csv")),False))
        if args.lineage:
            cases.append(("newRidge",rows(args.lineage),False))
        if args.recruits:
            def read(kind):
                return rows(args.recruits/(world+"Mixed"+kind+".csv"))
            low=read("Nurse")+read("Late")+read("Lower")
            cases.extend([("retained",low,True),("compact",low+read("Recruits"),True),
                          ("wide",low+read("Moor"),True)])
        for arm,plants,soft in cases:
            index=bins(volumes(plants,soft))
            for name,path in paths(world,stations):
                uid,*m=walk(path,index)
                other,*n=walk(path[::-1],index)
                assert uid==other and all(abs(i-j)<1.e-7 for i,j in zip(m,n))
                print(world,name,arm,"foliage" if soft else "capsule",uid,
                      *(f"{v:.6f}" for v in m),sep=",")


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("assertions required")
    main()
