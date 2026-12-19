"""V07 capacity study on captured Survey133B inputs. No placement output.

Only screen the space available under known grants. The mixed terrain
exports contain no fitted water, rock masks or live permission. Every
survivor still needs all three and a new ecological/ground contact solve.
"""
from collections import Counter,defaultdict
from pathlib import Path
from math import cos, floor, hypot, sin, sqrt, tau
import csv
import re
import struct
import sys


class Grid:
    def __init__(self):
        self.cells = defaultdict(list)

    def add(self,x,y,r,meta=None):
        self.cells[floor(x/6),floor(y/6)].append((x,y,r,meta))

    def neighbors(self,x,y,d):
        for i in range(floor((x-d)/6),floor((x+d)/6)+1):
            for j in range(floor((y-d)/6),floor((y+d)/6)+1):
                for a,b,r,tag in self.cells.get((i,j),()):
                    gap = hypot(a-x,b-y)
                    if gap<=d:
                        yield gap,r,tag

    def contacts(self,x,y,r):
        assert r<1.5
        for d,held,tag in self.neighbors(x,y,5.):
            if d<=held+r:
                yield tag


def faces(cm,x,y,r):
    # Match the Valley lower-left / upper-right diagonal and every
    # touched triangle, even where the support and crown cross cells.
    def meets(a,b):
        u,v = max(0.,a),max(0.,b)
        if u+v>4.:
            u = max(0.,min(4.,.5*(a-b+4.)))
            v = 4.-u
        return (u-a)**2+(v-b)**2<=r*r+1.e-10
    worst = 0.
    for i in range(floor((x-r)/4),floor((x+r)/4)+1):
        for j in range(floor((y-r)/4),floor((y+r)/4)+1):
            k = i+128+(j+128)*257
            a,b = x-4*i,y-4*j
            east,north = cm[k+1],cm[k+257]
            if meets(a,b):
                worst = max(worst,hypot(east-cm[k],north-cm[k]))
            if meets(4-a,4-b):
                worst = max(worst,hypot(east-cm[k+258],north-cm[k+258]))
    u,v = x/4,y/4
    k = floor(u)+128+(floor(v)+128)*257
    a,b = u-floor(u),v-floor(v)
    z = (cm[k]*(1-a-b)+cm[k+1]*a+cm[k+257]*b if a+b<=1. else
         cm[k+258]*(a+b-1)+cm[k+1]*(1-b)+cm[k+257]*(1-a))
    return .01*z,worst/400.


def envelope(header):
    # Conservative union over every allowed adult variant including
    # hillsides. Whip/Switch stay solid. A32 and A35 share the same slabs.
    text = header.read_text(encoding="ascii")
    slabs = {k:tuple(tuple(map(float,b.split(","))) for b in re.findall(r"{([-.,0-9]+)}",section))
             for k,section in re.findall(r"Band (SM_\w+)\[\]=\{(.*?)\};",text,re.S)}
    shapes = defaultdict(set)
    for code,mesh in re.findall(r'{(\d+),"(SM_\w+)"',text):
        assert slabs[mesh]
        shapes[int(code)].update(slabs[mesh])
    assert set(shapes)=={101,102,103,202,203,302,111,112,311}
    return shapes


def units(key):
    # Experiment keys only. Never use the sorted/display index as identity.
    key = (key ^ (key>>16))*0x7feb352d & 0xffffffff
    key = (key ^ (key>>15))*0x846ca68b & 0xffffffff
    return (key ^ (key>>16))/2**32


def locations(world,stems):
    salt = {"Wildwood":0x845b1ddb,"Corrie":0x996ef6ce,"Ridge":0xcdc194a5}[world]
    for row in sorted(stems,key=lambda d:int(d["Id"])):
        ident = int(row["Id"])
        key = ((ident&0xffffffff)^salt)
        # Some families remain alone. Others have an opening on one side
        # and two or three short side shoots on the other.
        if units(key^364)<.24:
            continue
        first = units(key^73)*tau
        for k in range(16):
            phase = (key^(k*0x9e3779b9))&0xffffffff
            d = 1.89+2.01*units(phase^7)
            a = first+(3.*units(phase^317)-1.5)
            size = round(.90+.16*units(phase^417),3)
            x = round(float(row["X"])+cos(a)*d,3)
            y = round(float(row["Y"])+sin(a)*d,3)
            yield (ident,k),x,y,size,int(row["Form"])


def open_stand(grid,shapes,x,y,z,r,size,form):
    adults = 0
    for d,extent,(code,seat,scale,solid,root) in grid.neighbors(x,y,10.):
        adults += solid
        if d<=r+root:
            return False
        if d>r+extent:
            continue
        if code not in shapes:
            return False
        for low,high,width in shapes[code]:
            if d>r+scale*width:
                continue
            a,b = seat+scale*low-.02,seat+scale*high+.02
            if form==0:
                # Whole proposed narrow column, including the buried stem.
                if b>=z-.34*size and a<=z+2.15*size:
                    return False
            else:
                for lo,hi,radius in shapes[form]:
                    if a<=z+hi*size and b>=z+lo*size and d<=radius*size+scale*width+.075:
                        return False
    return adults>=2


def candidates(site,world,compact,occupied):
    trees,protected,later,parents,cm,light,shapes = site
    dims = {111:(1.19,.64),112:(1.25,.53),311:(1.23,.87),0:(.60,.46)}
    count = Counter()
    groups = Counter()
    earlier = Grid()
    pressure = set()
    keys = set()
    for key,x,y,scale,parent in locations(world,parents):
        if groups[key[0]]==3:
            continue
        code = 0 if compact else parent
        width,limb = dims[code]
        crown = width*scale
        r = crown+.075
        count["examined"] += 1
        if (abs(x)>=477 or abs(y)>=477 or hypot(x,y)<=sqrt(45.)+r or
            (-r<=x<=68+r and abs(y)<=3.55+r) or (43-r<=x<=61+r and -r<=y<=7+r)):
            continue
        n = (round(x*.5)+256+513*(round(y*.5)+256))*4
        # Keep open pockets and the darkest interiors. This is a paired
        # sensitivity screen, not the full Ecoregions species decision.
        if not (15<=light[n]<=239 and light[n+3]>=26):
            continue
        count["light"] += 1
        z,slope = faces(cm,x,y,crown)
        if not (3.<z<79. and slope<=.52 and slope*width+.02<=limb):
            continue
        count["surface"] += 1
        if not open_stand(trees,shapes,x,y,z,r,scale,code):
            continue
        count["trees"] += 1
        if next(protected.contacts(x,y,r),None) is not None:
            continue
        count["fixed"] += 1
        affected = set(later.contacts(x,y,r))
        if occupied and affected:
            continue
        if next(earlier.contacts(x,y,r),None) is not None:
            continue
        earlier.add(x,y,r,key)
        pressure.update(affected)
        groups[key[0]] += 1
        keys.add(key)
    histogram = Counter(groups.values())
    outside = sum(hypot(float(t["X"]),float(t["Y"]))>100. and groups[int(t["Id"])]>=2 for t in parents)
    print(world,"narrow" if compact else "wide","held" if occupied else "fresh",dict(count),
          "space",len(keys),"one/two/three",*[histogram[k] for k in (1,2,3)],"beyond100",outside,
          "pressure",len(pressure),flush=True)
    return keys


def survey(folder,world,shapes):
    root = world+"Mixed"
    def records(label):
        with (folder/(root+label+".csv")).open(encoding="ascii",newline="") as stream:
            yield from csv.DictReader(stream)
    trees,protected,later = Grid(),Grid(),Grid()
    cm = struct.unpack("<66049i",(folder/(root+"Cm.bin")).read_bytes())
    light = (folder/(root+"Sun.rgba")).read_bytes()
    assert len(light)==513*513*4
    for a in records(""):
        solid = int(a["Body"])
        scale = float(a["Scale"])
        root_r = max(float(a["Root"]),1.15*scale*solid)
        trees.add(float(a["X"]),float(a["Y"]),float(a["Crown"]),
                  (int(a["Form"]),float(a["Z"]),scale,solid,root_r))
    parents = list(records("Preview"))
    counts = Counter()
    for row in records("PreviewBounds"):
        label = row["Kind"]
        counts[label] += 1
        valid = label in ("initial","event","A32")
        r = float(row["RadiusM"])
        assert 0.<r<=3.
        (protected if valid else later).add(float(row["X"]),float(row["Y"]),r,(label,int(row["Id"])))
    observed = (counts["initial"],counts["event"],counts["A32"])
    assert observed=={"Wildwood":(17550,477,473),"Corrie":(15403,292,378),"Ridge":(16100,230,494)}[world]
    assert len(parents)==observed[2]
    for a in parents:
        z,_ = faces(cm,float(a["X"]),float(a["Y"]),float(a["Crown"]))
        assert abs(z-float(a["Z"]))<1.e-6
    site = trees,protected,later,parents,cm,light,shapes
    for compact in (False,True):
        for occupied in (True,False):
            candidates(site,world,compact,occupied)


if __name__=="__main__":
    base = Path(sys.argv[1])
    bands = envelope(base/"Source/UnwrittenLands/Verdant/Arbor/CrownBands.h")
    for name in ("Wildwood","Corrie","Ridge"):
        survey(base,name,bands)
