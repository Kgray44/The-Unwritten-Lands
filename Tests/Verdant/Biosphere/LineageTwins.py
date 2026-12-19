"""Exact and local-neighbour comparisons. No camera or runtime state."""
import csv
from collections import Counter
import math
from pathlib import Path
import sys


def rows(path):
    with path.open(newline="") as src:
        out={(float(q["X"]),float(q["Y"])):int(q["Form"]) for q in csv.DictReader(src)}
    return out


def compare(label,region,w,r):
    left={xy:f for xy,f in w.items() if region(*xy)}
    right={xy:f for xy,f in r.items() if region(*xy)}
    common=left.keys()&right.keys()
    # Merely moving a trunk by a few centimetres does not break visual twins.
    bins={}
    for x,y in right:
        bins.setdefault((math.floor(x),math.floor(y)),[]).append((x,y))
    close=close_form=0
    for (x,y),f in left.items():
        u,v=math.floor(x),math.floor(y)
        near=[right[q] for i in range(u-1,u+2) for j in range(v-1,v+2)
              for q in bins.get((i,j),()) if math.hypot(x-q[0],y-q[1])<=1.]
        close+=bool(near)
        close_form+=f in near
    print(label,"Wildwood",len(left),"Ridge",len(right),"identical",len(common),
          sum(left[p]==right[p] for p in common),"within1m",close,close_form,
          "species",dict(sorted(Counter(right.values()).items())))
    # Compare occupied 8 m neighbourhoods as well as individual trunks.
    # This statistic still detects the same stand after a cell is jittered.
    def groups(src):
        keys={}
        for (x,y),f in src.items():
            key=math.floor(x/8.),math.floor(y/8.)
            keys.setdefault(key,Counter())[f//100]+=1
        return keys
    a,b=groups(left),groups(right)
    both=a.keys()&b.keys()
    union=a.keys()|b.keys()
    if union:
        dominant=lambda g: min(g,key=lambda k:(-g[k],k))
        print("blocks8m", label, len(a),len(b),"common",len(both),"union",len(union),
              "overlap",round(len(both)/len(union),4),
              "commonDominant",sum(dominant(a[k])==dominant(b[k]) for k in both))
    if label.startswith("fresh"):
        assert not common


# Independent cross-check of CoastField.h and Wildwood::Scatter. Compares
# even rejected candidates, so these are bounds and never accepted totals.
def check_domain(old,staged):
    def shuffle(x):
        x &= 0xffffffff
        x=((x^(x>>16))*0x7feb352d)&0xffffffff
        x=((x^(x>>15))*0x846ca68b)&0xffffffff
        return x^(x>>16)
    def unit(seed,i,j,k):
        return (shuffle(shuffle(seed^(k*0x85ebca6b))^(i*0x9e3779b9)^(j*0xb5297a4d))>>8)/16777216.
    def point(seed,i,j):
        return (3.08*(i+.04+.92*unit(seed,i,j,14134)),3.08*(j+.04+.92*unit(seed,i,j,14135)))
    seed=shuffle(204^0x54530116^0xcdc194a5^0xbd39ac67)
    assert seed==0x3bfb9950
    def read(path,domain):
        with path.open(newline="") as f:
            for q in csv.DictReader(f):
                uid=int(q["Id"])
                i=(uid&65535)-155
                j=((uid>>16)&65535)-155
                xy=(float(q["X"]),float(q["Y"]))
                assert uid>>32==204 and math.dist(point(domain,i,j),xy)<1.e-6
                yield i,j,xy
    if staged:
        assert sum(1 for _ in read(staged,seed))>0
    limits=[]
    for i,j,xy in read(old,204):
        if 0.<=xy[0]<144. and abs(xy[1])<48.:
            limits.append(min(math.dist(point(seed,i+dx,j+dy),xy)
                              for dx in (-1,0,1) for dy in (-1,0,1)))
    # At offsets >=2 the nearest possible hit is 3.3264 m away.
    assert len(limits)==324 and min(limits)>.1988
    assert [sum(v<=r for v in limits) for r in (.25,.5,1.)]==[3,25,103]
    print("pre-mask nearest possible to old Wildwood approach",len(limits),min(limits),
          sorted(limits)[len(limits)//2],"within .25/.50/1.00",3,25,103)


def match_native(control,log):
    """Compare the isolated verification pass with the native, unmodified Ridge."""
    import re
    simulator=(control/"Ridge.txt").read_text(encoding="utf-8-sig")
    live=log.read_text(errors="replace")
    def one(pattern,text):
        hits=re.findall(pattern,text)
        if len(hits)!=1:
            raise ValueError(f"Expected one record for {pattern}, got {len(hits)}")
        return hits[0]
    packet=r"original=(\d+) total=(\d+) physical=(\d+) slopes=(\d+) display=([0-9a-f]{16}) canopy=([0-9a-f]{16})"
    trial=one("fresh=1 "+packet,simulator)
    stock=re.findall("fresh=0 "+packet,simulator)
    if len(stock)!=3 or stock[0]!=stock[1] or stock[0][-1]!="e9206c1404374d35" or stock[2][-1]!="7a44f0a524e30890":
        raise ValueError("Missing restored Ridge or Wildwood reference")
    if one("RIDGE_MEASURE ok=1 stock="+stock[0][-1]+" "+packet,live)!=trial:
        raise ValueError("Native terrain and clearance masks disagree with the independent replay")
    for band in ("approach","shoulders","steep"):
        def sample(file):
            return one(file+r"\.csv "+band+r" sites=(\d+) bare=(\d+) sheltered=(\d+) mean=(\d+\.\d+)",simulator)
        a,b=sample("RidgeMixed"),sample("RidgeLineage")
        if a[0]!=b[0] or int(a[0])<=0:
            raise ValueError(f"Mismatched {band} sites")
        values=" ".join(f"{k}={x}/{y}" for k,x,y in zip(("sites","bare","sheltered","mean"),a,b))
        if live.count(f"RIDGE_COVER band={band} {values}")!=1:
            raise ValueError(f"Native {band} measurements differ")
        print(band,values)
    if "LogExit: Exiting" not in live or re.search("Fatal error|Ensure condition failed|: Error:",live):
        raise ValueError("Unclean engine session")
    print("PASS independent Ridge assembly and ecological shade only. No placement or visual claim.")


def report(control,new=None,log=None):
    if log:
        match_native(control,log)
    check_domain(control/"WildwoodMixed.csv",new)
    tests={"island":lambda x,y:True,"walk":lambda x,y:0.<=x<144. and abs(y)<48.,
           "tread":lambda x,y:0.<=x<68. and abs(y)<12.,
           "flank":lambda x,y:1.<=x<63. and -39.<=y< -10.}
    for layer in ("","Late","Nurse","Lower","Recruits"):
        path=control/("WildwoodMixed"+layer+".csv")
        if not path.is_file():
            continue
        w=rows(path)
        r=rows(control/("RidgeMixed"+layer+".csv"))
        for name,region in tests.items():
            compare(f"baseline {layer or 'canopy'} {name}",region,w,r)
            if not layer and new:
                compare("fresh canopy "+name,region,w,rows(new))


if __name__=="__main__":
    report(*(Path(p) for p in sys.argv[1:]))
