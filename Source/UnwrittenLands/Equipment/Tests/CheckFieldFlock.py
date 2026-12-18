"""Confirm actual moving-subject AF receipts and three clean shutter files. Inspect the photos separately."""
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

from AuditFieldWalk import png_size, digest
from CheckFieldHistogram import stats


def subject_detail(log,folder,source,u,v,mm=120.):
    """Check the 2x tile against the stored exposure after the player turns away."""
    w,h=png_size(source)
    x,y=map(int,re.search(r"FIELD_DETAIL subject x=(\d+) y=(\d+)",log).groups())
    _,tail=log.split(f"FIELD_LOUPE detail=1 mm={mm:.1f}")
    leaf,=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',tail)
    review=folder/(leaf+".png")
    assert not review.is_symlink() and review.resolve().parent==folder.resolve()
    assert png_size(review)==(w,h) and review.stat().st_size<=32*1024**2
    def start(extent,count,offset):
        return max(0,min(extent-count,(extent-count)//2+round(offset*w)))
    cw,ch=min(w,512),min(h,288)
    assert abs(start(w,cw,u)-x)<=1 and abs(start(h,ch,v)-y)<=1
    cols,rows=min(cw,int(.41*w)),min(ch,int(.36*h))
    scale=min(w/580.,max(.85,min(2.,h/800.)))
    left,top=int(w*.5-cols+.5),int(h*.5-rows-9*scale+.5)
    with Image.open(review) as image:
        actual=np.asarray(image.crop((left,top,left+2*cols,top+2*rows)).convert("RGB"),dtype=np.int16)
    # Subject telemetry rounds to five decimals, so allow one pixel
    # of origin ambiguity without relaxing colour or scale checks.
    def candidates(base,room,estimate):
        return [n for n in (estimate,estimate-1,estimate+1) if base<=n<=base+room]
    with Image.open(source) as image:
        for a in candidates(x,cw-cols,start(w,cols,u)):
            for b in candidates(y,ch-rows,start(h,rows,v)):
                raw=np.asarray(image.crop((a,b,a+cols,b+rows)).convert("RGB"),dtype=np.int16)
                if np.ptp(raw,axis=(0,1)).max()<32:
                    continue
                errors=np.abs(actual.reshape(rows,2,cols,2,3)-raw[:,None,:,None,:])
                contrast=np.ptp(raw,axis=2)
                strong=(np.abs(raw-raw[rows//2,cols//2]).max(axis=2)>25) | (contrast>65)
                if (errors.mean()<1.5 and np.percentile(errors,99)<=4 and
                    (not strong.any() or errors.transpose(0,2,1,3,4)[strong].mean()<2.)):
                    print("Subject detail",review.name,"source",source.name,"mean error",errors.mean())
                    return
    raise AssertionError("2x review missed the shutter-time subject region")


def check(log,folder):
    assert "FIELD_WALK PASS" in log and "FIELD_FLOCK complete" in log and "FIELD_RESTORED flock" in log
    assert not re.search("FIELD_WALK (FAIL|DEFER)|Fatal error|Ensure condition failed|LogPython: Error",log)
    parts=log.split("FIELD_FLOCK shutter=")
    assert len(parts)==4 and log.count("FIELD_PRINT ok=1")==3 and log.count("GENESIS_PHOTO position=")==3
    readings=re.compile(r"FIELD_SUBJECT species=Silver gull id=(\d+) retained=(\d) cm=([\d.]+) u=([-\d.]+) v=([-\d.]+)")
    depths=[]
    bird,=re.findall(r"FIELD_PAN id=(\d+)",log)
    images=set()
    assert log.count("FIELD_PRESENTED id=")==3,"need final-frame marks for all three shots"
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
        visible,=re.findall(r"FIELD_PRESENTED id=(\d+) u=([-\d.]+) v=([-\d.]+)",before)
        assert visible[0]==bird,"different subject at render time"
        live_u,live_v=map(float,visible[1:])
        live_y=live_v*width/height
        assert .12<(-live_u,live_u,-live_y)[expected]<=.2101
        assert max(abs(live_u),abs(live_y))<=.2101
        print("Final mark",round(live_u,4),round(live_y,4),"shift in pixels",
              round((live_u-horizontal)*width,2),round((live_v-float(v))*width,2))
        hist,=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",after)
        assert stats(file)==tuple(map(int,hist))
        images.add(digest(file))
        print(file.name,"120 mm",focus/100,"m","subject",target,"retained",held,"frame fractions",round(horizontal,4),round(vertical,4))
    assert len(images)==3
    assert max(depths)-min(depths)>1.,"need a tracked gull at changing depth"
    subject_detail(log,folder,file,live_u,live_v)
    print("PASS focus and verified files. Inspect subject position, detail and occlusion separately.")


if __name__=="__main__":
    check(Path(sys.argv[1]).read_text(encoding="utf-8-sig",errors="replace"),Path(sys.argv[2]))
