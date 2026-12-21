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
    # The synthetic selection deliberately changes the very first row of
    # each group. All later ordinals must keep their original carriers.
    inputs=["WOODLAND_PALMATE active=1 snapshot=7a44f0a524e30890 lists=1",
            "CANOPY_REGIONS enabled=1 snapshot=7a44f0a524e30890 total=8922",
            "WILDWOOD_FOREST digest=845b1ddb trees=8922 bodies=8594 outside=8598 groups=13 ids=2f28620e5b94821d",
            "LANDSCAPE ready trees=8594 total=81399 groups=77"]
    proposals=[]
    batches=[]
    expected={}
    body=0
    ordinals={11202:0,11203:0}
    with (root/"WildwoodMixed.csv").open(encoding="ascii") as file:
        for i,r in enumerate(b.csv.DictReader(file)):
            key=11000+int(r["Form"])
            if key in ordinals and r["Slope"]=="1":
                n=ordinals[key]
                ordinals[key]+=1
                tree=int(r["Id"])
                if not n:
                    expected[tree]=2
                    proposals.append(f"WOODLAND_FORK id={tree} key={key} ordinal={n} carrier={body} sector=2 result=6")
                    mesh="SM_PalmarRelease_Vault2" if key==11202 else "SM_Reiteration_Reach2"
                else:
                    mesh="SM_Palmate_Vault" if key==11202 else "SM_Scaffold_Reach"
                batches.append(f"WOODLAND_FORK_BATCH id={tree} key={key} ordinal={n} row={i} carrier={body} mesh={mesh} index={max(0,n-1)}")
            body+=int(r["Body"])
    assert body==8594
    report=("WOODLAND_FORK_DONE directions=10080 stem=10066 head=4 lower=2 proposals=2 "
            "opening=0 ground=0 map=0 contested=0 provisional=2 draws=4 live=0")
    survey="\n".join(inputs+layers+rows+proposals+batches+[report,end])
    gaps=b.registered(survey)
    assert b.selected(survey,gaps)==expected
    altered=[survey.replace("live=0","live=1"),survey.replace("sector=2","sector=1",1),
             survey.replace(proposals[0],proposals[1]),survey.replace("draws=4","draws=3"),
             survey.replace(batches[2],batches[3]),survey.replace("stem=10066","stem=10078"),
             survey.replace("SM_PalmarRelease_Vault2","SM_Palmate_Vault"),
             survey.replace(" index=0"," index=1",1),survey.replace(" carrier="," carrier=9",1),
             survey.replace(" row="," row=9",1),survey.replace("provisional=2","provisional=1"),
             survey.replace("7a44f0a524e30890","7a44f0a524e30891")]
    for i,broken in enumerate(altered):
        try:
            b.selected(broken,gaps)
        except ValueError:
            continue
        raise AssertionError(i)
    print(f"PASS {len(batches)} roster joins and {len(altered)} altered plans rejected")
    print(f"PASS {len(sample)*8} exhaustive comparisons and {len(bad)} corrupted receipts rejected")


if __name__=="__main__":
    check(Path(sys.argv[1]))
