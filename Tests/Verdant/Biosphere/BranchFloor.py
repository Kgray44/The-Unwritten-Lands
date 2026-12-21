"""Measure the vertical room left above archived holds, without assuming a plant height."""
import argparse
import csv
from hashlib import sha256
from math import cos, sin, radians, floor, hypot, ceil
from pathlib import Path
import struct
import re

FILES = {
    ".csv":"22dc23bb97facbdc65c81907c3b8b27b18f2ed8acb1670d281c7118309684db9",
    "Floor.csv":"c9d9fe259a2e406f160f6a1829032c17c7275b2945079bab1e7a99b13fd210d7",
    "Wood.csv":"4857d4980687429f44dcb8e14b42e286f203e0e83f0fc48ece92c7f8f1203c25",
    "Cm.bin":"eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752",
}
GAP = .075
GUARD = 2*.024


def terrain(grid,x,y):
    i,j = floor(x/4),floor(y/4)
    if not (-128<=i<128 and -128<=j<128):
        raise ValueError("outside terrain")
    a,b = x/4-i,y/4-j
    k = (j+128)*257+i+128
    if a+b<=1:
        return .01*(grid[k]*(1-a-b)+grid[k+1]*a+grid[k+257]*b)
    return .01*(grid[k+258]*(a+b-1)+grid[k+1]*(1-b)+grid[k+257]*(1-a))


def anchor(row):
    return float(row["X"]),float(row["Y"])


def load(root):
    def raw(name):
        data=(root/("WildwoodMixed"+name)).read_bytes()
        if sha256(data).hexdigest()!=FILES[name]:
            raise ValueError("wrong archive "+name)
        return data
    def records(name):
        return csv.DictReader(raw(name).decode("ascii").splitlines())
    grid=struct.unpack("<66049i",raw("Cm.bin"))
    holds={anchor(r):float(r["RadiusM"]) for r in records("Floor.csv")}
    if len(holds)!=97690:
        raise ValueError("duplicate hold")
    donors=[]
    for r in records(".csv"):
        xy=anchor(r)
        # Existing roots are independently retained by the adult contact tests.
        if abs(holds.pop(xy)-max(.32,float(r["Root"])))>1.e-10:
            raise ValueError("wrong adult footprint")
        if r["Slope"]=="1" and r["Form"] in ("202","203"):
            donors.append(r)
    if len(holds)!=88768 or len(donors)!=1260:
        raise ValueError("changed roster")
    for r in records("Wood.csv"):
        if abs(holds.pop(anchor(r))-float(r["Radius"])-GAP)>1.e-9:
            raise ValueError("wrong woody footprint")
    if len(holds)!=86151:
        raise ValueError("wrong remaining ground list")
    buckets={}
    for (x,y),radius in holds.items():
        if not 0<radius<=3:
            raise ValueError("oversized prior")
        buckets.setdefault((floor(x/12),floor(y/12)),[]).append((x,y,radius,terrain(grid,x,y)))
    return donors,buckets


def profile(row):
    # Match Reiteration.h. The lower four chords stay fixed across sectors.
    if row["Form"]=="203":
        return ((.3389960019259466,.06366178495012634,7.460625),(.18,-.27,7.88),
                (.06,-.53,8.76),(.04,-.42,10.4),(0,0,12))
    return ((.08979619168144165,.009276490180610136,7.385),(.45,-.09,7.81),
            (.73,-.16,8.69),(.68,-.14,10.4),(0,0,12))


def budget(row,buckets):
    x,y=anchor(row)
    s,z,yaw=map(float,(row["Scale"],row["Z"],row["Yaw"]))
    c,d=s*cos(radians(yaw)),s*sin(radians(yaw))
    # Maximum expanded reach 5.95*1.06 + 3 + .075 + .048 < 12 m.
    if not .90<=s<=1.06:
        raise ValueError("scale outside signed range")
    possible=[]
    i,j=floor(x/12),floor(y/12)
    for u in range(i-1,i+2):
        for v in range(j-1,j+2):
            for px,py,r,ground in buckets.get((u,v),()):
                edge=r+GAP+GUARD
                if hypot(px-x,py-y)<=5.95*s+edge:
                    possible.append((px,py,edge,ground))
    def world(point):
        a,b,h=point
        return x+c*a-d*b,y+d*a+c*b,z+s*h
    def chord(a,b):
        ax,ay,az=world(a)
        bx,by,bz=world(b)
        dx,dy=bx-ax,by-ay
        length=hypot(dx,dy)
        n=max(1,ceil(length/.025))
        swept=.60*s+length/(2*n)
        for px,py,r,h in possible:
            # Closest approach of a finite 2D segment to the old disc.
            # Find the first *midpoint* inside the padded disk, never
            # the nearest point alone. Every following slice is higher.
            limit=r+swept
            if length:
                along=((px-ax)*dx+(py-ay)*dy)/length
                cross=((px-ax)*dy-(py-ay)*dx)/length
                if abs(cross)>limit+1.e-10:
                    continue
                begin=along-max(0.,limit**2-cross**2)**.5
                k=max(0,ceil(n*begin/length-.5-1.e-9))
            else:
                k=0
            for t in range(k,min(n,k+2)):
                m=(t+.5)/n
                if hypot(ax+dx*m-px,ay+dy*m-py)<=limit+1.e-10:
                    yield az+(bz-az)*t/n-.15*s-h-GUARD,px,py
                    break
    path=profile(row)
    base=min((q for a,b in zip(path,path[1:]) for q in chord(a,b)),default=None)
    for sector in range(8):
        u,v=cos(radians(sector*45)),sin(radians(sector*45))
        a,b=(1.60*u,1.60*v,13.30),(3.10*u,3.10*v,14.55)
        cx,cy,_=world(b)
        matches=list(chord(path[-1],a))+list(chord(a,b))
        if base is not None:
            matches.append(base)
        matches.extend((z+s*13.35-h-GUARD,px,py) for px,py,r,h in possible
                       if hypot(px-cx,py-cy)<=2.85*s+r+1.e-10)
        yield min(matches,default=None)


def survey(root):
    donors,buckets=load(root)
    for row in donors:
        for sector,threshold in enumerate(budget(row,buckets)):
            yield int(row["Id"]),sector,threshold


def registered(data):
    """Validate the full UE readback before looking up any single branch."""
    if "WOODLAND_HEADROOM_INVALID" in data:
        raise ValueError("stale or incomplete component scan")
    summary = re.findall(r"WOODLAND_HEADROOM_DONE groups=(\d+) older=(\d+) young=4858 vault=955 reach=305 pad_m=0\.623\r?$",data,re.M)
    if len(summary)!=1 or data.count("WOODLAND_HEADROOM_DONE")!=1:
        raise ValueError("missing final component recheck")
    groups,older=map(int,summary[0])
    layers=re.findall(r"WOODLAND_LAYER group=(\d+) young=([01]) n=(\d+) crc=[a-f0-9]{8} mesh=(\S+)\r?$",data,re.M)
    if (len(layers)!=groups or data.count("WOODLAND_LAYER ")!=groups or
        [int(r[0]) for r in layers]!=list(range(groups)) or
        [sum(int(r[2]) for r in layers if r[1]==kind) for kind in "01"]!=[older,4858] or older<64119):
        raise ValueError("incomplete lower batches")
    records=re.findall(r"WOODLAND_HEADROOM id=(\d+) group=11(20[23]) gaps=(-?\d+\.\d{5}(?:,-?\d+\.\d{5}){7})\r?$",data,re.M)
    order="".join(f"{tree} {form}\n" for tree,form,_ in records).encode("ascii")
    if (len(records)!=1260 or data.count("WOODLAND_HEADROOM ")!=1260 or
        sha256(order).hexdigest()!="5613e91a0b5a263ce850c077cf1b85ac1101e0ea6069501bd7508326bbeff5b0"):
        raise ValueError("changed 7a44 hillside roster")
    gaps={(int(tree),k):float(gap) for tree,_,values in records for k,gap in enumerate(values.split(","))}
    if any(abs(g)>999. for g in gaps.values()):
        raise ValueError("invalid gap")
    # 999 is the empty cell sentinel. Rounded zero requires refinement.
    return gaps


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("archive",type=Path)
    cli.add_argument("--inspect",type=int,nargs="*",default=[])
    cli.add_argument("--registered",type=Path)
    args=cli.parse_args()
    if args.registered:
        gaps=registered(args.registered.read_text(encoding="utf8",errors="replace"))
        print("registered bounds",len(gaps),"refine",sum(g<=0 for g in gaps.values()),
              "no overlap",sum(g==999 for g in gaps.values()),"minimum",min(gaps.values()))
        for tree in args.inspect:
            print("GT",tree,[gaps[tree,i] for i in range(8)])
    observations=list(survey(args.archive))
    bounds=[(limit[0],tree,k) for tree,k,limit in observations if limit is not None]
    print("survey only",len(observations),"with possible overlaps",len(bounds),"minimum",min(bounds))
    for row in observations:
        if row[0] in args.inspect:
            print(*row)
