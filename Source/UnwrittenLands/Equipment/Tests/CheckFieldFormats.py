"""Check the private -FieldFormatProof route. The additional SDR reference read makes timing non-representative."""
from pathlib import Path
import math
import re
import sys

from AuditFieldWalk import digest,png_size
from CheckFieldHistogram import stats
from CheckFieldJournal import verify_record
from CheckFieldReview import tiles
import numpy as np

TRACE=r'Tracing Screenshot "(ScreenShot\d+)" taken with size: (\d+) x (\d+)'


def readings(log):
    assert not re.search("FIELD_WALK (FAIL|DEFER)|Fatal error|Ensure condition failed|LogPython: Error|Unhandled Exception",log)
    assert "FIELD_WALK PASS" in log and "FIELD_FRAMES complete" in log
    assert "FIELD_RESTORED formats" in log and "FIELD_WALK distance=" in log
    assert log.count("FIELD_PRINT ok=1")==log.count("FIELD_LENS mm=")==log.count("FIELD_GATE decoded=")==5
    assert log.count("FIELD_GATE reference=")==5 and log.count("GENESIS_PHOTO position=")==6
    assert "FIELD_INPUT +Gamepad_LeftShoulder" in log and "FIELD_INPUT +Gamepad_FaceButton_Top" in log
    assert log.count("FIELD_INPUT +Tab ")==4 and log.count("FIELD_INPUT +LeftControl ")==4
    source,=re.findall(r"FIELD_FRAMES source=(\d+)x(\d+)",log)
    w,h=map(int,source)
    assert w>=512 and h>=360 and w*h<=1920*1080
    _,*takes=log.split("FIELD_FRAMES take=")
    assert len(takes)==5
    for n,(a,b) in enumerate(((3,2),(4,3),(1,1),(16,9),(w,h)),1):
        part=takes[n-1]
        assert part.startswith(str(n)+"\n")
        guide,shutter=part.split("FIELD_INPUT +LeftMouseButton ")
        before,after=shutter.split("FIELD_PRINT ok=1 ")
        scale=min(w//a,h//b)
        x,y=a*scale,b*scale
        if n<5:
            fmt,=re.findall(r"FIELD_FORMAT shape=(\d) source=(\d+)x(\d+) left=(\d+) top=(\d+) size=(\d+)x(\d+)",before)
            assert tuple(map(int,fmt))==(n,w,h,(w-x)//2,(h-y)//2,x,y)
        else:
            assert "FIELD_FORMAT shape=" not in before
        match,=re.findall(r"FIELD_LENS mm=([\d.]+) horizontal=([\d.]+)",before)
        assert float(match[0])==50 and abs(float(match[1])-math.degrees(2*math.atan(.36*x/w)))<.006
        ref,=re.findall(r"FIELD_GATE reference=([a-fA-F0-9]{64})",before)
        actual,=re.findall(r"FIELD_GATE decoded=([a-fA-F0-9]{64})",before)
        assert ref==actual and int(ref,16)>0,"decoded image differs from same-frame region"
        hist,=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",before)
        assert after.startswith(f"size={x}x{y} ")
        finder,=re.findall(TRACE,guide)
        shot,=re.findall(TRACE,before)
        assert finder[1:]==source and tuple(map(int,shot[1:]))==(x,y)
        yield "finder",finder[0],w,h,None
        yield "photo",shot[0],x,y,tuple(map(int,hist))
        if n==3:
            display,quick=after.split("FIELD_FRAMES quick")
            assert "FIELD_REVIEW verified=" in display and "FIELD_INPUT +O " in quick
            review,=re.findall(TRACE,display)
            ordinary,=re.findall(TRACE,quick)
            assert "GENESIS_PHOTO position=" in quick and "FIELD_GATE" not in quick
            assert review[1:]==ordinary[1:]==source
            yield "review",review[0],w,h,None
            yield "quick",ordinary[0],w,h,None


def compare(full,quick,square,review,width,height):
    # Require a landscape test viewport and some usable texture on each
    # side. The game is running, so compare patches, not identical pixels.
    side=(width-height)//2
    assert side>96
    for left in (8,width-side+8):
        region=(left,height*.22,side-16,height*.54)
        scene=tiles(full,region)
        outside=tiles(quick,region)
        assert scene.mean()>.06
        assert .69<outside.mean()/scene.mean()<1.31
        assert np.abs(scene-outside).mean()<.075
    extent=.72*height
    offset=min(width/580.,max(.85,min(2.,height/800.)))*9.
    native=tiles(square,(0,0,height,height))
    shown=tiles(review,(round((width-extent)/2),round((height-extent)/2-offset),extent,extent))
    assert np.abs(native-shown).mean()<.055
    assert np.corrcoef(native.mean(axis=1),shown.mean(axis=1))[0,1]>.94


def inspect(log,saved):
    folder=saved/"Screenshots"/"WindowsEditor"
    seen=set()
    photos=[]
    other={}
    for kind,leaf,x,y,hist in readings(log):
        path=folder/(leaf+".png")
        assert not path.is_symlink() and path.resolve().parent==folder.resolve()
        assert path.stat().st_size<=32*1024**2 and png_size(path)==(x,y)
        assert leaf not in seen
        seen.add(leaf)
        if hist:
            assert stats(path)==hist
            photos.append(path)
        else:
            other[kind]=path
        print(kind,path.name,x,y)
    assert len({digest(p) for p in photos})==5
    compare(photos[-1],other["quick"],photos[2],other["review"],*png_size(photos[-1]))
    verify_record(log,saved,None,photos)
    print("PASS five format captures, full-size quick shot, same-frame pixel checks and metadata. Inspect the original finder and square review.")


if __name__=="__main__":
    inspect(Path(sys.argv[1]).read_text(encoding="utf-8-sig",errors="replace"),Path(sys.argv[2]))
