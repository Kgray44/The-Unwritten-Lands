"""Match the two perspective runs to the local numbered Wayfinder album."""
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"UI"/"Tests"))
from WayfinderAudit import png_size, digest


def evidence(source, folder):
    if re.search(r"FIELD_WALK (FAIL|DEFER)|Fatal error|Assertion failed|Ensure condition failed|Unhandled Exception",source):
        raise ValueError("The editor reported failure or deferral.")
    if source.count("FIELD_WALK PASS")!=1:
        raise ValueError("Missing a complete FieldWalk run.")
    clarity = "FIELD_CLARITY PASS" in source
    if len(re.findall("FIELD_WALK distance=",source))<(2 if clarity else 3):
        raise ValueError("Missing the walks before and after each shutter.")
    samples = re.findall(r"FIELD_CHECK phase=(\d+) first=(True|False) prints=(\d+)",source)
    for index,first in enumerate(("False","True")):
        checks = (("2",first,str(index)),("0",first,str(index+1)))
        if clarity:
            checks = (("4",first,str(6*index)),("0",first,str(6+index)))
        for sample in checks:
            if sample not in samples:
                raise ValueError(f"Missing perspective check {sample}.")
    # Diagnostic Shot and the final O control also produce numbered PNGs.
    # Only a shutter followed by a matching completion counts as a field print.
    pending = None
    captured = None
    field = False
    prints = []
    names = set()
    for line in source.splitlines():
        if "GENESIS_PHOTO position=" in line:
            if pending or captured:
                raise ValueError("Overlapping shared screenshot requests.")
            pending = line
        if "FIELD_CAMERA Checking photograph" in line:
            if not pending or field:
                raise ValueError("Unmatched field shutter.")
            field = True
        trace = re.search(r'Tracing Screenshot "(ScreenShot[0-9]{1,12})" taken with size: (\d+) x (\d+)',line)
        if trace and pending:
            name,w,h = trace.groups()
            if name in names or captured:
                raise ValueError("Ambiguous screenshot identity.")
            names.add(name)
            captured = (folder/(name+".png"),int(w),int(h))
        result = re.search(r"FIELD_PRINT ok=(\d) size=(\d+)x(\d+) throughVerificationMs=([\d.]+)",line)
        if result:
            ok,w,h,latency = result.groups()
            if not field or not captured or ok!="1" or captured[1:]!=(int(w),int(h)):
                raise ValueError("Unverified print or mismatched dimensions.")
            path = captured[0]
            if path.resolve().parent!=folder.resolve() or path.is_symlink() or path.stat().st_size>32*1024**2:
                raise ValueError("Unsupported album entry.")
            if png_size(path)!=captured[1:]:
                raise ValueError("Image dimensions differ from the viewport.")
            prints.append((path,digest(path),float(latency)))
            pending = captured = None
            field = False
    expected = 2+int("FIELD_PAD PASS" in source)+6*("FIELD_OPTICS PASS" in source)+5*("FIELD_FACES PASS" in source)
    expected += int("FIELD_APERTURE PASS" in source)
    if clarity:
        expected=7
    if "FIELD_STORAGE PASS" in source:
        if source.count("FIELD_CAMERA Storage unavailable")!=1 or "FIELD_PRINT ok=0" in source:
            raise ValueError("Storage denial not exercised")
        cancelled, = re.findall(r"FIELD_REVIEW cancelling id=(\d+)",source)
        discarded, = re.findall(r"FIELD_REVIEW discarded id=(\d+)",source)
        assert cancelled==discarded
        events = re.findall(r"FIELD_REVIEW (\w+)",source)
        assert events==["cancelling","closed","discarded","verified","closed"], events
        expected += 1
    if "FIELD_SURVEY PASS" in source:
        subjects = re.findall(r"FIELD_SUBJECT ([\w-]+)",source)
        if subjects != ["canopy","meadow","rain-bank","storm","telephoto","night"]:
            raise ValueError("Missing survey subject")
        review = re.findall(r"FIELD_REVIEW (verified=\d+x\d+|closed)",source)
        cycles = 5 if "-FieldMarks" in source and "FIELD_AID prepared=" not in source else 3
        if len(review)!=2*cycles or review[1::2]!=["closed"]*cycles or any(
                not token.startswith("verified=") or not all(0<int(v)<=640 for v in token[9:].split("x"))
                for token in review[::2]):
            raise ValueError("Missing review loads or cleanup")
        tele = re.findall(r"FIELD_LENS mm=200\.0 horizontal=([\d.]+) focusCm=([\d.]+)",source)
        baseline = re.findall(r"FIELD_MANUAL startCm=([\d.]+)",source)
        # Earlier fixtures began from the fixed 25 m landscape setting.
        start = float(baseline[-1]) if baseline else 2500.
        assert 30.<=start<=1000000.
        if len(tele)!=1 or abs(float(tele[0][0])-10.286)>.05 or abs(float(tele[0][1])-min(1000000.,start*1.4**9))>.1:
            raise ValueError("Telephoto framing or focus was not applied")
        expected += len(subjects)
    if len(prints)!=expected or len({row[1] for row in prints})!=expected:
        raise ValueError(f"Expected {expected} distinct, verified field photographs.")
    if field or bool(pending)!=("FIELD_FACES PASS" in source) or bool(pending)!=bool(captured):
        raise ValueError("Unmatched photograph.")
    return prints


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("folder",type=Path)
    args = parser.parse_args()
    try:
        source = args.log.read_text(encoding="utf-8-sig",errors="replace")
        prints = evidence(source,args.folder)
    except (OSError,ValueError) as exc:
        parser.exit(1,f"Field walk unverified. {exc}\n")
    for path,sha,ms in prints:
        print(path.name,sha,ms,"ms including verification")
    print("PASS numbered photo integrity. Inspect overlays and framing separately.")
