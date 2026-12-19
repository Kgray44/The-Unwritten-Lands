"""Match FieldPair receipts to local album files and continued finder ownership."""
import argparse
import math
from pathlib import Path
import re
from AuditFieldWalk import digest, png_size
from CheckFieldHistogram import stats


def check_eye(log,saved):
    row, = re.findall(r"FIELD_EYE target=([\d.]+) head=([\d.]+) offAxis=([\d.]+) lens=([\d.]+)",log)
    target,head,miss,lens = map(float,row)
    assert log.count("FIELD_EYE ")==1 and log.index("FIELD_SITTER cm=")<log.index("FIELD_EYE ")<log.rindex("FIELD_INPUT +LeftMouseButton ")
    assert 30.<=target<=450. and 3.<head-target<14. and 0.<=miss<2.
    assert abs(target-lens)<1. and abs(target-saved)<1. and abs(head-saved)>2.
    shutter, _ = log.rsplit("FIELD_INPUT +LeftMouseButton ",1)[1].split("FIELD_LENS mm=")
    assert shutter.count("FIELD_IRIS ")==1
    iris, = re.findall(r"FIELD_IRIS pick=0 a=([\d.]+),([\d.]+) b=([\d.]+),([\d.]+) "
                       r"head=([\d.]+) applied=1 focus=([\d.]+)(?=\s|$)",shutter)
    a,ma,b,mb,bone,applied=map(float,iris)
    assert all(math.isfinite(v) for v in (a,ma,b,mb,bone,applied))
    assert 30.<=a<=450. and 30.<=b<=450. and abs(a-b)<7.
    assert 0.<=ma<2. and ma+.2<mb<9. and 3.<bone-a<14.
    assert abs(target-a)<1. and abs(head-bone)<1. and abs(saved-a)<1. and abs(applied-saved)<=.06
    return target,head


def verify(log, folder):
    if log.count("FIELD_PAIR PASS")!=1 or re.search(
            r"FIELD_PAIR (FAIL|DEFER)|Fatal error|Ensure condition failed|Unhandled Exception|LogPython: Error:",log):
        raise ValueError("Missing complete paired trial")
    expected = [("peer",50,90.,0),("host",50,90.,0)]
    if "-fieldhostfirst" in log.lower().split():
        expected.reverse()
    angle = lambda mm: math.degrees(2.*math.atan(18./mm))
    if "FIELD_DUO PASS" in log:
        expected.extend([("peer",70,angle(30),3200),("host",30,angle(70),0)])
    sitter="-fieldsitter" in log.lower().split()
    eyes="-fieldeyes" in log.lower().split()
    assert not eyes or (sitter and "-fieldshoulders" not in log.lower().split())
    if sitter:
        assert "FIELD_DUO PASS" in log and log.count("FIELD_SITTER cm=")==1
        expected.append(("host",105 if eyes else 55 if "-fieldshoulders" in log.lower().split() else 75,90.,0))
    if not (log.count("FIELD_PRINT ok=")==log.count('Tracing Screenshot "ScreenShot')==
            log.count("FIELD_INPUT +LeftMouseButton ")==len(expected)):
        raise ValueError("Unmatched shutter, extra photo or missing print result")
    prints = []
    dropped = []
    current = None
    for line in log.splitlines():
        if "FIELD_INPUT +LeftMouseButton " in line:
            assert current is None and len(prints)<len(expected)
            current = dict(saved=False,complete=False,held=False)
        if current is None:
            continue
        if "FIELD_EDGE " in line and "goal=1" in line and not current["complete"]:
            dropped.append(expected[len(prints)][0])
        if "FIELD_CAMERA Photograph saved" in line:
            current["saved"] = True
        lens = re.search(r"FIELD_LENS mm=([\d.]+) horizontal=([\d.]+).* kelvin=(\d+)",line)
        if lens:
            assert "lens" not in current
            current["lens"] = tuple(map(float,lens.groups()))
            if "FIELD_SUBJECT_DEPTH" in log:
                current["focus"] = float(re.search(r" focusCm=([\d.]+)",line)[1])
        trace = re.search(r'Tracing Screenshot "(ScreenShot\d+)" taken with size: (\d+) x (\d+)',line)
        if trace:
            assert "file" not in current
            name,w,h = trace.groups()
            path = folder/(name+".png")
            assert not path.is_symlink() and path.resolve().parent==folder.resolve()
            assert path.stat().st_size<=32*1024**2 and int(w)*int(h)<=9*1024**2
            assert png_size(path)==(int(w),int(h))
            current.update(file=path,size=(int(w),int(h)),sha=digest(path))
        hist = re.search(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",line)
        if hist:
            assert "hist" not in current and stats(current["file"])==tuple(map(int,hist.groups()))
            current["hist"] = True
        result = re.search(r"FIELD_PRINT ok=(\d) size=(\d+)x(\d+)",line)
        if result:
            assert result[1]=="1" and not current["complete"]
            assert current["size"]==(int(result[2]),int(result[3]))
            current["complete"] = True
        hold = re.search(r"FIELD_HOLD side=(\w+) ticks=(\d+) elapsed=([\d.]+) local=4 remote=4 lens=([\d.]+) observer=([\d.]+) saved=1",line)
        if hold:
            assert current["complete"] and not current["held"]
            side,mm,other,kelvin = expected[len(prints)]
            assert hold[1]==side and int(hold[2])>0 and 0.<=float(hold[3])<=7.
            assert abs(float(hold[4])-angle(mm))<.2 and abs(float(hold[5])-other)<.2
            current["held"] = True
        if current["complete"] and ("FIELD_INPUT +C " in line or current["held"]):
            prints.append(current)
            current = None
    assert current is None and len(prints)==len(expected)
    assert len({p["sha"] for p in prints})==len(expected)
    for (side,mm,_,kelvin),shot in zip(expected,prints):
        print(side,shot["file"].name,shot["size"],"saved notice",shot["saved"],"held through verification",shot["held"])
    if dropped:
        raise ValueError("Lowered before verification on "+", ".join(dropped))
    if not all(p["held"] and p["saved"] for p in prints):
        raise ValueError("Missing a post-shutter hold or saved confirmation")
    if any(log.count(marker)!=len(expected) for marker in
           ("FIELD_LENS mm=", "FIELD_HIST pixels=", "FIELD_HOLD side=", "FIELD_CAMERA Photograph saved")):
        raise ValueError("Unpaired lens, hold or output measurement")
    for (_,mm,_,kelvin),shot in zip(expected,prints):
        focal,horizontal,wb = shot["lens"]
        assert focal==mm and abs(horizontal-angle(mm))<.06 and wb==kelvin and shot["hist"]
    if "FIELD_SUBJECT_DEPTH" in log:
        rows = re.findall(r"FIELD_SUBJECT_DEPTH side=(peer|host) cm=([\d.]+)",log)
        assert "FIELD_DUO PASS" in log and [s for s,_ in rows]==["peer","host"]
        for (side,target),photo in zip(rows,prints[2:]):
            assert abs(photo["focus"]-float(target))<8., "Saved focus missed the other photographer"
            print(side,"subject depth cm",target,"saved focus cm",photo["focus"])
    if sitter:
        last=log.split("FIELD_SITTER cm=")[1]
        target=float(last.split()[0])
        assert " f=2.83 bias=-1.00 kelvin=0" in last
        if eyes:
            print("PASS eye and head planes cm",check_eye(log,prints[-1]["focus"]),"saved focus cm",prints[-1]["focus"])
        else:
            assert abs(prints[-1]["focus"]-target)<8.
            print("PASS unobstructed portrait, head distance cm",target,"saved focus cm",prints[-1]["focus"])
    return prints


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("folder",type=Path)
    args = parser.parse_args()
    try:
        rows = verify(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.folder)
    except (ValueError,AssertionError,KeyError,OSError) as exc:
        parser.exit(1,f"Unverified pair. {exc}\n")
    print("PASS independent exposure receipts, paired views and sustained raised state",len(rows))
