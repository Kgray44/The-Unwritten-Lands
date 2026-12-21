"""Archive-only checks. No UE launch or simulated registration verdict."""
from pathlib import Path
from math import ceil, cos, sin, radians, hypot
import sys
import BranchFloor as b


def exhaustive(row, buckets, sector):
    x,y=b.anchor(row)
    z,s=float(row["Z"]),float(row["Scale"])
    angle=radians(float(row["Yaw"]))
    a=radians(sector*45)
    path=b.profile(row)+((1.6*cos(a),1.6*sin(a),13.3),(3.1*cos(a),3.1*sin(a),14.55))
    pts=[(x+s*(u*cos(angle)-v*sin(angle)),y+s*(v*cos(angle)+u*sin(angle)),z+s*h) for u,v,h in path]
    discs=[d for group in buckets.values() for d in group if abs(d[0]-x)<12 and abs(d[1]-y)<12]
    best=999.
    def visit(u,v,r,low):
        nonlocal best
        for px,py,pr,pz in discs:
            if hypot(px-u,py-v)<=r+pr+.075+.048+1.e-10:
                best=min(best,low-pz-.048)
    for (u,v,h),(i,j,t) in zip(pts,pts[1:]):
        length=hypot(i-u,j-v)
        n=max(1,ceil(length/.025))
        for k in range(n):
            m=(k+.5)/n
            visit(u+(i-u)*m,v+(j-v)*m,.60*s+length/(2*n),h+(t-h)*k/n-.15*s)
    visit(*pts[-1][:2],2.85*s,z+13.35*s)
    return best


def check(root):
    donors,buckets=b.load(root)
    sample=donors[::97]+[r for r in donors if int(r["Id"]) in (876176081056,876178571318,876178636853)]
    assert {r["Form"] for r in sample}=={"202","203"}
    for r in sample:
        for k,gap in enumerate(b.budget(r,buckets)):
            slow=exhaustive(r,buckets,k)
            assert abs((999 if gap is None else gap[0])-slow)<1.e-8,(r["Id"],k,gap,slow)

    layers=["WOODLAND_LAYER group=0 young=0 n=81399 crc=aa001234 mesh=Plants",
            "WOODLAND_LAYER group=1 young=1 n=4858 crc=bbccee01 mesh=Young"]
    rows=[f"WOODLAND_HEADROOM id={r['Id']} group=11{r['Form']} gaps="+",".join(["4.00000"]*8) for r in donors]
    end="WOODLAND_HEADROOM_DONE groups=2 older=81399 young=4858 vault=955 reach=305 pad_m=0.623"
    text="\n".join(layers+rows+[end])
    assert len(b.registered(text))==10080
    bad=[text.replace("4858","4857",1),text.replace("group=1 ","group=0 ",1),
         text.replace(rows[0]+"\n",""),text.replace(rows[1],rows[0]),
         text.replace("4.00000","nan",1),text.replace("4.00000","1000.00000",1),
         text.replace(end,""),text+"\nWOODLAND_HEADROOM_INVALID reason=3",
         text.replace("pad_m=0.623","pad_m=0.600"),text+"\n"+end]
    for i,broken in enumerate(bad):
        try:
            b.registered(broken)
        except ValueError:
            continue
        raise AssertionError(i)
    print(f"PASS {len(sample)*8} exhaustive comparisons and {len(bad)} corrupted receipts rejected")


if __name__=="__main__":
    check(Path(sys.argv[1]))
