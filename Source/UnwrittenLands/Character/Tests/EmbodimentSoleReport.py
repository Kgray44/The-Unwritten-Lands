"""Read a complete 60 Hz PIE boot study. Signed distances are in centimetres.

A complete survey can show bad fit. The +/-0.5 cm band is an inspection
criterion. Classification here is for the sampled tread, not all footwear.
"""
import argparse
from collections import Counter
from math import dist, isfinite
from pathlib import Path
import re
from statistics import median

STAGES = ("flat","downhill","uphill","across +Y","across -Y")
ANGLES = (0.,0.,180.,90.,-90.)
PATCHES = ("heel in","heel out","tread in","tread out")


def need(ok, reason):
    if not ok:
        raise ValueError(reason)


def grade(series):
    if max(series)<-.5:
        return "inside"
    if min(series)>.5:
        return "above"
    if max(map(abs,series))<=.5:
        return "within"
    return "mixed"


def inspect(path):
    s = path.read_text(encoding="utf-8-sig",errors="replace")
    need(all(t in s for t in ("EMBODY_COURSE PASS sole study stances=5 samples=60","Log file closed"))
         and not re.search(r": Error:|LogMaterial: Warning:|EMBODY_\w+ (?:FAIL|DEFER)|GENESIS_REVIEW YIELD|Ensure condition failed",s),
         "Incomplete session or engine errors")
    command, = re.findall(r"LogInit: Command Line: (.+)",s)
    flags = {k for k in command.split() if k.startswith("-") and not k.lower().startswith(
        ("-abslog=", "-execcmds=", "-modelcontextprotocolport="))}
    need({"-ExplorerSoleStudy","-ExplorerCourse","-ExplorerOutfit","-ExplorerWelt","-ExplorerShots",
          "-benchmark","-fps=60"}<=flags, "Incorrect boot route")
    if flags & {"-ExplorerSoleFit","-ExplorerFooting"}:
        extra = re.findall(r"EMBODY_SOLE_CHECKS stage=(\d+) additional=(\d+)",s)
        need([int(i) for i,_ in extra]==list(range(5)) and all(4<=int(v)<=36 for _,v in extra),
             "Missing or excessive correction traces")
    views = re.findall(r"EMBODY_SOLE_VIEW stage=(\d+) yaw=(\S+) pitch=(\S+)",s)
    shots = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size: 1014 x 550',s)
    need(len(views)==len(shots)==len(set(shots))==5,"Missing screenshot or view")
    for i,(j,angle,slope) in enumerate(views):
        need(int(j)==i and abs((float(angle)-ANGLES[i]+180)%360-180)<.1,"Wrong orientation")
        need(abs(float(slope)-(0.,-13.496,13.496,0.,0.)[i])<.1,"Wrong ramp angle")
        need((Path("Saved/Screenshots/WindowsEditor")/(shots[i]+".png")).is_file(),"Missing PNG")
    rows = re.findall(r"EMBODY_SOLE stage=(\d+) index=(\d+) foot=(\d+) count=(\S+) cm=(\S+) ankle=(\S+) ball=(\S+)",s)
    order = [(j,i,f) for j in range(5) for i in range(12) for f in range(2)]
    need([tuple(map(int,row[:3])) for row in rows]==order,"Require two feet for each consecutive settled pose")
    patches = {(j,f,k):[] for j in range(5) for f in range(2) for k in range(4)}
    counts = {}
    for (j,_,f),row in zip(order,rows):
        sizes = tuple(map(int,row[3].split(",")))
        values = list(map(float,row[4].split(",")))
        ankle,ball = map(float,row[5:])
        need(len(values)==len(sizes)==4 and min(sizes)>=3 and all(isfinite(d) and abs(d)<40.
             for d in [*values,ankle,ball]),"Missing samples or implausible reading")
        need(counts.setdefault(f,sizes)==sizes,"Sole sample set changed")
        for k,value in enumerate(values):
            patches[j,f,k].append(value)
    print(path.name, "vertices per foot",counts,"inner and outer heel then inner and outer tread")
    grades = Counter()
    for j,name in enumerate(STAGES):
        print(shots[j],name)
        for f in (0,1):
            parts = [patches[j,f,k] for k in range(4)]
            grades.update(grade(values) for values in parts)
            print("  ",("L","R")[f], *(f"{median(p):+.2f} {grade(p)}" for p in parts))
    print("Survey complete",dict(grades))
    return flags,counts,shots,patches


def departure(path):
    s = path.read_text(encoding="utf-8-sig",errors="replace")
    if "-ExplorerSoleWalk" not in s:
        return None
    need("EMBODY_DEPART PASS" in s,"Missing release checks")
    rows = re.findall(r"EMBODY_DEPART frame=(\d+) ground=(\d) checks=(\d+) position=(\S+) joints=(\S+)",s)
    need([int(row[0]) for row in rows]==list(range(143)), "Missing release poses")
    poses = []
    for _,ground,checks,location,offsets in rows:
        xyz,joints = list(map(float,location.split(","))),list(map(float,offsets.split(",")))
        need(len(xyz)==3 and len(joints)==24 and all(isfinite(v) for v in xyz+joints),"Bad release sample")
        poses.append((xyz,int(ground),[joints[i:i+3] for i in range(0,24,3)]))
    need(len({row[2] for row in rows[6:73]})==1, "Correction trace while moving")
    return poses


def compare_departure(a,b):
    if a is None and b is None:
        return
    need(a and b, "Require both runs")
    capsule = max(dist(x[0],y[0]) for x,y in zip(a,b))
    print(f"Maximum capsule difference {capsule:.4f} cm")
    need(capsule<=.1 and all(x[1]==y[1] for x,y in zip(a,b)), "Motion or landing changed")
    span = delta = 0.
    for x,y in zip(a,b):
        for i in (0,1,2,4,5,6):
            span = max(span,abs(dist(*x[2][i:i+2])-dist(*y[2][i:i+2])))
    for i in range(12,73):
        delta = max(delta,max(dist(x,y) for x,y in zip(a[i][2],b[i][2])))
    print(f"Maximum segment length change {span:.4f} cm, moving joint difference after 0.20 s {delta:.4f} cm")
    need(span<.1 and delta<.25, "Inspect leg lengths or release")
    print("PASS matched capsule, landing, leg lengths and moving pose")


def compare(base,test):
    a,n,ids,x = base
    b,m,other,y = test
    need(n==m and not set(ids).intersection(other),"Check sole tessellation and captures")
    switch = "-ExplorerFooting" if "-ExplorerFooting" in b else "-ExplorerSoleFit"
    need(b==a|{switch} and not a & {"-ExplorerSoleFit","-ExplorerFooting"},"Only change the boot fitting option")
    if switch=="-ExplorerFooting":
        need("-ExplorerSoleWalk" not in b,"Use EmbodimentGround to compare the moving solver")
    for j,name in enumerate(STAGES):
        def distances(items):
            return [abs(d) for key,values in items.items() if key[0]==j for d in values]
        for metric in (median,max):
            before,after = metric(distances(x)),metric(distances(y))
            print(f"{name} {metric.__name__} absolute gap {before:.3f} to {after:.3f}")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control",type=Path)
    parser.add_argument("trial",type=Path,nargs="?")
    args = parser.parse_args()
    control = inspect(args.control)
    if args.trial:
        compare(control,inspect(args.trial))
        compare_departure(departure(args.control),departure(args.trial))
