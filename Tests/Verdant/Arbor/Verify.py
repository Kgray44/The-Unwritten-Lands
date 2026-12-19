"""Validate a private authoring receipt, or an admitted Valley A/B pair."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import sys

# An integrated comparison can run without the offline authoring tools.
VARIANTS = ("Spire", "Gale", "Break")


def require(ok, issue):
    if not ok:
        raise ValueError(issue)


def read(path):
    text = Path(path).read_text(errors="replace")
    require("Log file closed" in text, "incomplete log")
    require(not re.search(r"Fatal error|: Error:|Ensure condition failed|Failed to compile Material|"
                          r"default material will be used|VALLEY FAIL",text,re.I), "engine error")
    return text


def check_pointer(pointer, data, name):
    digest = hashlib.sha256(data).hexdigest()
    require(pointer.splitlines()==["version https://git-lfs.github.com/spec/v1",
                                   "oid sha256:"+digest, "size "+str(len(data))],
            "missing or wrong LFS content for "+name)


def pinned(revision, folder, needle=False):
    """Check Core's actual comparison files against Arbor's immutable LFS blobs."""
    require(re.fullmatch("[0-9a-f]{40}",revision),"full local commit required")
    root = Path(__file__).resolve().parents[3]
    stem = "RedSpruceC" if needle else "RedSpruce"
    names = ["M_"+stem]+[prefix+"_"+stem+"_"+n for n in VARIANTS for prefix in ("MI","SM")]
    if needle:
        names.append("T_RedSpruce_Shoots")
    total = 0
    for name in names:
        key = "Content/UnwrittenLands/Verdant/Arbor/"+name+".uasset"
        pointer = subprocess.check_output(["git","cat-file","blob",revision+":"+key],cwd=root,text=True)
        path = Path(folder)/(name+".uasset")
        require(0 < path.stat().st_size < 8*1024**2,"unexpected size "+name)
        data = path.read_bytes()
        check_pointer(pointer,data,name)
        total += len(data)
    print("PASS",revision,len(names),"spruce LFS objects",total,"bytes")


def render_vertices(m):
    # Recomputed tangents cannot share one vertex where adjacent faces have
    # opposite UV handedness. In spruce LOD2 this is the low bend of a bough.
    wedges = set()
    for face in m.faces:
        (x,y),(a,b),(c,d) = (m.uv[i] for i in face)
        orientation = (a-x)*(d-y)-(b-y)*(c-x)>0.
        wedges.update((i,orientation) for i in face)
    return len(wedges)


def authored(path, folder, texture_log=None):
    sys.path.insert(0, str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Arbor"))
    text = read(path)
    jobs = re.findall(r"LogPython: ARBOR (A1|A1C|A1D|A2|A2F|A2G|A3M|A3B) PASS",text)
    require(len(jobs)==1, "missing or ambiguous authoring receipt")
    if jobs==["A1"]:
        import Spruce as plants
        species = "RedSpruce"
        require(tuple(plants.HABITS)==VARIANTS,"unexpected A1 catalogue")
    elif jobs==["A1C"]:
        import Needle as plants
        import Branchlets
        species = "RedSpruceC"
        require(tuple(plants.HABITS)==VARIANTS,"unexpected A1C catalogue")
    elif jobs==["A1D"]:
        import Rooted as plants
        species="RedSpruceD"
        require(tuple(plants.HABITS)==VARIANTS,"unexpected A1D catalogue")
    elif jobs==["A2G"]:
        import GroveMaple as plants
        species = "SugarMaple"
        require(tuple(plants.HABITS)==("Vault","Reach"),"unexpected A2G catalogue")
    elif jobs==["A3M"]:
        import StandMaple as plants
        species = "SugarMaple"
        require(tuple(plants.HABITS)==("Whip","Vault","Reach","Elder","Windfall"),"unexpected valley maples")
    elif jobs==["A3B"]:
        import Birch as plants
        species = "PaperBirch"
        require(tuple(plants.HABITS)==("Switch","Lantern","Coppice"),"unexpected valley birches")
    elif jobs==["A2F"]:
        import ForestFloor as plants
        species = "ForestFloor"
        require(tuple(plants.HABITS)==("Christmas","Cushion","Dog","Orange","Lowbush","WakeRobin",
                                      "Rye","Plume"),"unexpected A2F catalogue")
    else:
        import Maple as plants
        species = "SugarMaple"
        require(tuple(plants.HABITS)==("Whip","Crown","Elder","Windfall"),"unexpected A2 catalogue")
    expected = set() if jobs==["A1D"] else {"M_"+species}
    if jobs==["A1C"]:
        expected.add(Branchlets.NAME)
    if texture_log:
        require(jobs==["A1C"],"unexpected texture substitution")
        replacement=read(texture_log)
        require(replacement.count("LogPython: ARBOR A1C texture PASS")==1 and
                replacement.count("LogPython: ARBOR shoots 1024x1024 linear masks alpha=.48")==1 and
                replacement.count("LogPython: ARBOR saved ")==1,"missing or ambiguous texture receipt")
    for name in plants.HABITS:
        if jobs==["A1D"]:
            key="MI_RedSpruceC_"+name
            require(text.count(f"ARBOR A1D uses {plants.ROOT}{key}.{key}")==1,"lost material "+key)
            expected.add("SM_"+species+"_"+name)
        else:
            expected.update(prefix+"_"+species+"_"+name for prefix in ("SM","MI"))
        for level in range(len(plants.SIZES)):
            m = plants.model(name,level)
            key = f"ARBOR {name} lod={level} triangles={len(m.faces)} vertices={render_vertices(m)} sections=1"
            require(text.count(key)==1, "native mismatch "+key)
    files = [f for f in Path(folder).glob("*.uasset") if f.stem in expected or
             f.stem=="M_"+species or f.stem.startswith(("MI_"+species+"_","SM_"+species+"_"))]
    require({f.stem for f in files}==expected, "unexpected asset set")
    for f in files:
        name = f.stem
        record=replacement if texture_log and name==Branchlets.NAME else text
        require(f"ARBOR saved {plants.ROOT}{name}.{name}" in record, "missing "+name)
        require(0 < f.stat().st_size < 8*1024**2, "unexpected size "+name)
        data = f.read_bytes()
        require(data[:4]==bytes.fromhex("c1832a9e"), "not native "+name)
        for value in ("c:/users/", "c:\\users\\", "d:/unwrittenlands/", "d:\\unwrittenlands\\"):
            for encoding in ("ascii","utf-16le"):
                require(value.encode(encoding) not in data.lower(), "private path "+name)
    print("PASS",len(files),"native assets",sum(f.stat().st_size for f in files),"bytes")


def split(text, control, needle=False, mixed=None, roots=False):
    rows = re.findall(r"ARBOR V02 split=(\d+) mesh=(\w+) instances=(\d+) poses=([0-9a-f]{8})",text)
    stem = "SM_RedSpruceC_" if needle else "SM_RedSpruce_"
    if roots:
        require(not control and not needle and mixed is None,"wrong root comparison")
        stem="SM_RedSpruceD_"
    expected = [stem+n for n in VARIANTS]+["SM_FirNanite"]
    if control:
        expected = ["SM_FirNanite"]*4
    if mixed is not None:
        require(not control and mixed in ("baseline","maples"),"wrong mixed comparison")
        expected += [expected[0]]*2 if mixed=="baseline" else ["SM_SugarMaple_Vault","SM_SugarMaple_Reach"]
        require([int(r[2]) for r in rows]==[15,18,11,7620,1,1],"unexpected mixed groups")
    require([row[1] for row in rows]==expected,"missing or wrong meshes")
    require([row[0] for row in rows]==list(map(str,range(len(expected)))),"groups")
    total = sum(int(row[2]) for row in rows)
    require(all(int(r[2])>0 for r in rows) and 0<total-int(rows[3][2])<=512,"patch count")
    key = f"ARBOR V02 READY control={int(control)} total={total} digest=84a44bd3"
    require(text.count(key)==1 and text.index(key)<text.index("VALLEY_BEGIN"),"late or absent swap")
    require("end=fallback" not in text,"render fallback")
    end = re.search(r"ARBOR V02 end=travel visible=1 samples=(\d+) stock=1",text)
    require(end and int(end[1])>1 and end.start()>text.index("VALLEY PASS"),"restore or weather")
    return tuple((n,poses) for _,_,n,poses in rows)


def stations(before, after):
    size, a, river = before
    other, b, trial = after
    require(river and river==trial,"river changed")
    require(size==other and a.keys()==b.keys(),"different captures")
    for label in a:
        require(all(abs(x-y)<.001 for x,y in zip(a[label],b[label],strict=True)),label)


def matched(control, candidate, needle=False, mixed=False, roots=False):
    # Core owns the actual cameras, CSV, image and return-pose checks.
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
    from Compare import audit
    if roots:
        baseline=split(read(control),False,needle=True)
        trial=split(read(candidate),False,roots=True)
    elif mixed:
        baseline=split(read(control),False,needle,"baseline")
        trial=split(read(candidate),False,needle,"maples")
    else:
        baseline=split(read(control),True)
        trial=split(read(candidate),False,needle)
    require(baseline==trial,"tree transforms changed")
    stations(audit(control),audit(candidate))
    print("PASS matched stations, weather, river and grouped tree transforms",baseline)


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    options = cli.add_mutually_exclusive_group(required=True)
    options.add_argument("--author",nargs=2,metavar=("LOG","FOLDER"))
    options.add_argument("--corrected-c",nargs=3,metavar=("MESH_LOG","TEXTURE_LOG","FOLDER"))
    options.add_argument("--pin",nargs=2,metavar=("COMMIT","FOLDER"))
    options.add_argument("--pin-c",nargs=2,metavar=("COMMIT","FOLDER"))
    options.add_argument("--pair-c",nargs=2,metavar=("CONTROL","CANDIDATE"))
    options.add_argument("--pair-d",nargs=2,metavar=("SPRUCE_C","ROOTS_D"))
    options.add_argument("--pair-mixed",nargs=3,metavar=("SPRUCE_B_OR_C","SIX_GROUP_CONTROL","MAPLES"))
    options.add_argument("--pair",nargs=2,metavar=("CONTROL","CANDIDATE"))
    args = cli.parse_args()
    if args.author:
        authored(*args.author)
    elif args.corrected_c:
        meshes,texture,folder=args.corrected_c
        authored(meshes,folder,texture)
    elif args.pin:
        pinned(*args.pin)
    elif args.pin_c:
        pinned(*args.pin_c,needle=True)
    else:
        if not __debug__:
            raise RuntimeError("Core audit requires assertions enabled")
        if args.pair_d:
            matched(*args.pair_d,roots=True)
        elif args.pair_mixed:
            edition,baseline,maples=args.pair_mixed
            require(edition in ("B","C"),"specify the active spruce set B or C")
            matched(baseline,maples,needle=edition=="C",mixed=True)
        else:
            matched(*(args.pair_c or args.pair),needle=bool(args.pair_c))
