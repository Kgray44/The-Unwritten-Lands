"""Confirm actual moving-subject AF receipts and three clean shutter files. Inspect the photos separately."""
from pathlib import Path
import re
import sys

from AuditFieldWalk import png_size, digest
from CheckFieldHistogram import stats


def check(log,folder):
    assert "FIELD_WALK PASS" in log and "FIELD_FLOCK complete" in log and "FIELD_RESTORED flock" in log
    assert not re.search("FIELD_WALK (FAIL|DEFER)|Fatal error|Ensure condition failed|LogPython: Error",log)
    parts=log.split("FIELD_FLOCK shutter=")
    assert len(parts)==4 and log.count("FIELD_PRINT ok=1")==3 and log.count("GENESIS_PHOTO position=")==3
    subjects=re.findall(r"FIELD_SUBJECT species=Silver gull id=(\d+) retained=(\d) cm=([\d.]+) u=([-\d.]+) v=([-\d.]+)",log)
    assert len(subjects)>5
    drift=False
    for prev,now in zip(subjects,subjects[1:]):
        if prev[0]==now[0] and now[1]=="1":
            drift|=abs(float(prev[2])-float(now[2]))>1.
    assert drift,"need a tracked gull at changing depth"
    images=set()
    for expected,part in zip((41,93,144),parts[1:]):
        assert part.startswith(str(expected)+"\n")
        before,after=part.split("FIELD_LENS mm=120.0 ")
        tracked=re.findall(r"FIELD_SUBJECT species=Silver gull id=(\d+) retained=(\d) cm=([\d.]+)",before)
        assert tracked,"check field of view and crossing times"
        target,held,depth=tracked[-1]
        focus=float(re.search(r"focusCm=([\d.]+)",after)[1])
        assert abs(focus-float(depth))<.1
        saved=after.split("FIELD_PRINT ok=1")[0]
        leaf,=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',saved)
        file=folder/(leaf+".png")
        assert not file.is_symlink() and file.resolve().parent==folder.resolve()
        assert file.stat().st_size<=32*1024**2
        width,height=png_size(file)
        assert width*height<=9*1024**2
        hist,=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",after)
        assert stats(file)==tuple(map(int,hist))
        images.add(digest(file))
        print(file.name,"120 mm",focus/100,"m","subject",target,"retained",held)
    assert len(images)==3
    print("PASS focus and verified files. Inspect subject position, detail and occlusion separately.")


if __name__=="__main__":
    check(Path(sys.argv[1]).read_text(encoding="utf-8-sig",errors="replace"),Path(sys.argv[2]))
