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
    readings=re.compile(r"FIELD_SUBJECT species=Silver gull id=(\d+) retained=(\d) cm=([\d.]+) u=([-\d.]+) v=([-\d.]+)")
    depths=[]
    bird,=re.findall(r"FIELD_PAN id=(\d+)",log)
    images=set()
    for expected,part in enumerate(parts[1:]):
        assert part.startswith(str(expected)+"\n")
        setup,fixed=parts[expected].split(f"FIELD_FLOCK fixed={expected}\n")
        assert readings.findall(setup)[-1][:2]==(bird,"1"),"not tracking before pan stopped"
        before,after=part.split("FIELD_LENS mm=120.0 ")
        assert readings.search(before),"check field of view and crossing times"
        tracked=readings.findall(fixed+before)
        assert all(row[:2]==(bird,"1") for row in tracked),"subject changed or had to be reacquired"
        target,held,depth,u,v=tracked[-1]
        depths.append(float(depth))
        radius=16.74/(float(depth)*36/120)
        acquire=min(.045,radius+.009,3*radius)
        offset=(float(u)**2+float(v)**2)**.5
        assert acquire+.0001<offset,"shutter inside initial acquisition bracket"
        focus=float(re.search(r"focusCm=([\d.]+)",after)[1])
        assert abs(focus-float(depth))<.1
        saved=after.split("FIELD_PRINT ok=1")[0]
        leaf,=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',saved)
        file=folder/(leaf+".png")
        assert not file.is_symlink() and file.resolve().parent==folder.resolve()
        assert file.stat().st_size<=32*1024**2
        width,height=png_size(file)
        assert width>0 and height>0 and width*height<=9*1024**2
        horizontal,vertical=float(u),float(v)*width/height
        travel=(-horizontal,horizontal,-vertical)[expected]
        assert .12<travel<=.2101,"need left, right and upper thirds with a moving subject"
        assert max(abs(horizontal),abs(vertical))<=.2101
        hist,=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",after)
        assert stats(file)==tuple(map(int,hist))
        images.add(digest(file))
        print(file.name,"120 mm",focus/100,"m","subject",target,"retained",held,"frame fractions",round(horizontal,4),round(vertical,4))
    assert len(images)==3
    assert max(depths)-min(depths)>1.,"need a tracked gull at changing depth"
    print("PASS focus and verified files. Inspect subject position, detail and occlusion separately.")


if __name__=="__main__":
    check(Path(sys.argv[1]).read_text(encoding="utf-8-sig",errors="replace"),Path(sys.argv[2]))
