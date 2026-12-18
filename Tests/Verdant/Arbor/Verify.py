"""Validate a private authoring receipt, or an admitted Valley A/B pair."""
import argparse
from pathlib import Path
import re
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


def authored(path, folder):
    sys.path.insert(0, str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Arbor"))
    import Spruce
    require(tuple(Spruce.HABITS)==VARIANTS,"unexpected A1 catalogue")
    text = read(path)
    require("ARBOR A1 PASS" in text, "missing authoring receipt")
    expected = {"M_RedSpruce"}
    for name in Spruce.HABITS:
        expected.update(prefix+"_RedSpruce_"+name for prefix in ("SM","MI"))
        for level in range(4):
            m = Spruce.model(name,level)
            key = f"ARBOR {name} lod={level} triangles={len(m.faces)} vertices={len(m.points)} sections=1"
            require(text.count(key)==1, "native mismatch "+key)
    files = list(Path(folder).glob("*.uasset"))
    require({f.stem for f in files}==expected, "unexpected asset set")
    for f in files:
        name = f.stem
        require(f"ARBOR saved {Spruce.ROOT}{name}.{name}" in text, "missing "+name)
        require(0 < f.stat().st_size < 8*1024**2, "unexpected size "+name)
        data = f.read_bytes()
        require(data[:4]==bytes.fromhex("c1832a9e"), "not native "+name)
        for value in ("C:/Users/", "C:\\Users\\", "D:/UnwrittenLands/", "D:\\UnwrittenLands\\"):
            for encoding in ("ascii","utf-16le"):
                require(value.encode(encoding) not in data, "private path "+name)
    print("PASS",len(files),"native assets",sum(f.stat().st_size for f in files),"bytes")


def split(text, control):
    rows = re.findall(r"ARBOR V02 split=(\d+) mesh=(\w+) instances=(\d+) poses=([0-9a-f]{8})",text)
    expected = ["SM_RedSpruce_"+n for n in VARIANTS]+["SM_FirNanite"]
    if control:
        expected = ["SM_FirNanite"]*4
    require([row[1] for row in rows]==expected,"missing or wrong meshes")
    require([row[0] for row in rows]==["0","1","2","3"],"groups")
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


def matched(control, candidate):
    # Core owns the actual cameras, CSV, image and return-pose checks.
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
    from Compare import audit
    baseline = split(read(control), True)
    require(baseline==split(read(candidate), False), "tree transforms changed")
    stations(audit(control),audit(candidate))
    print("PASS matched stations, weather, river and grouped tree transforms",baseline)


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    options = cli.add_mutually_exclusive_group(required=True)
    options.add_argument("--author",nargs=2,metavar=("LOG","FOLDER"))
    options.add_argument("--pair",nargs=2,metavar=("CONTROL","CANDIDATE"))
    args = cli.parse_args()
    if args.author:
        authored(*args.author)
    else:
        if not __debug__:
            raise RuntimeError("Core audit requires assertions enabled")
        matched(*args.pair)
