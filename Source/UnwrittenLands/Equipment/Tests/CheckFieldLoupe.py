"""Compare both review inputs against the original on the default-scale spin route."""
import argparse
from pathlib import Path
import re

import numpy as np
from PIL import Image

from AuditFieldWalk import png_size
from CheckFieldReview import tiles,switches,verify_marks
from CheckFieldSpin import review


def check(log,folder):
    review(log)
    assert log.count("FIELD_INSPECTION begin")==log.count("FIELD_INSPECTION complete")==1
    assert not re.search("FIELD_WALK (FAIL|DEFER)|LogPython: Error:|Fatal error|Ensure condition failed",log)
    segment=log.split("FIELD_INSPECTION begin")[1].split("FIELD_INSPECTION complete")[0]
    for mark in ("FIELD_PRINT ok=1","FIELD_REVIEW verified=","FIELD_REVIEW closed","FIELD_RESTORED inspection"):
        assert segment.count(mark)==1,mark
    assert re.findall(r"FIELD_LOUPE detail=(\d) mm=([\d.]+)",segment)==[(d,"50.0") for d in "10101"]
    files=[folder/(leaf+".png") for leaf in re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',segment)]
    extra=[]
    if "-FieldMarks" in log:
        opened=segment.split("FIELD_REVIEW verified=")[1].split("FIELD_REVIEW closed")[0]
        _,edges,returned=switches(opened,True)
        for state in (edges,returned):
            assert state.count('Tracing Screenshot "')==1
        extra=files[-2:]
        files=files[:-2]
    if "-FieldWorker" in log:
        leaf,=re.findall(r'FIELD_WORKER saved=(ScreenShot\d+\.png) size=',segment)
        assert segment.count("FIELD_TIME encodedMs=")==1 and len(files)==5
        assert segment.index("FIELD_WORKER saved=")<segment.index("FIELD_REVIEW verified=")
        files.insert(0,folder/leaf)
        overlap="-FieldOverlap" in log
        assert log.count("FIELD_WORKER saved=")==(2 if overlap else 1)
        assert log.count("FIELD_WORKER_QUICK complete")==1
        tail=log.split("FIELD_INSPECTION complete")[1].split("FIELD_WORKER_QUICK complete")[0]
        assert tail.count("GENESIS_PHOTO position=")==tail.count("FIELD_INPUT +O ")==1
        quick,=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',tail)
        assert folder/(quick+".png") not in files and png_size(folder/(quick+".png"))==png_size(files[0])
        if overlap:
            race=log.split("FIELD_OVERLAP begin")[1].split("FIELD_OVERLAP complete")[0]
            assert race.count("GENESIS_PHOTO position=")==2 and race.count("FIELD_PRINT ok=1")==1
            standard,=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',race)
            field,=re.findall(r'FIELD_WORKER saved=(ScreenShot\d+\.png) size=',race)
            assert standard+".png"!=field and field!=leaf
            assert png_size(folder/field)==png_size(folder/(standard+".png"))==png_size(files[0])
            print("Quick shot and worker",standard,field,"quick shot before commit",
                  race.index("Tracing Screenshot")<race.index("FIELD_WORKER saved="))
    assert len(files)==len(set(files))==6
    source,full,near,back,pad,again=files
    w,h=png_size(source)
    assert 640<=w<=4096 and 360<=h<=4096 and w*h<=9*1024**2
    assert len(set(files+extra))==len(files)+len(extra)
    for path in files+extra:
        assert path.resolve().parent==folder.resolve() and not path.is_symlink()
        assert path.stat().st_size<=32*1024**2 and png_size(path)==(w,h)
    scale=min(w/580.,max(.85,min(2.,h/800.)))
    fit=min(.82,.72)
    a,b=fit*w,fit*h
    area=(round((w-a)/2),round((h-b)/2-9*scale),round(a),round(b))
    ref=tiles(source,(0,0,w,h))
    for frame in (full,back,again):
        assert np.abs(ref-tiles(frame,area)).mean()<.055
    cols,rows=min(512,int(.41*w)),min(288,int(.36*h))
    x,y=(w-512)//2+(512-cols)//2,(h-288)//2+(288-rows)//2
    left,top=int(w*.5-cols+.5),int(h*.5-rows-9*scale+.5)
    def pixels(file):
        with Image.open(file) as image:
            return np.asarray(image.convert("RGB"),dtype=np.int16)
    if extra:
        def inset(frame):
            l,t,width,height=area
            return pixels(frame)[t:t+height,l:l+width]
        verify_marks(source,inset(full),inset(extra[0]),opened,opened)
    original=pixels(source)[y:y+rows,x:x+cols]
    assert original.std(axis=(0,1)).max()>5,"choose a more detailed composition"
    for frame in [near,pad]+extra[1:]:
        rendered=pixels(frame)[top:top+2*rows,left:left+2*cols]
        errors=np.abs(rendered.reshape(rows,2,cols,2,3)-original[:,None,:,None,:])
        print(source.name,frame.name,cols,rows,"mean channel error",float(errors.mean()),"p99",np.percentile(errors,99))
        assert errors.mean()<1.5 and np.percentile(errors,99)<=4
    print("PASS centre at two screen pixels per source pixel, wheel, D-pad, full frame and return to exploration")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    args=parser.parse_args()
    check(args.log.read_text(encoding="utf-8-sig",errors="replace"),
          Path(__file__).resolve().parents[4]/"Saved/Screenshots/WindowsEditor")
