"""Audit the viewed depth, final camera cache and three real Windward shutters."""
from pathlib import Path
import re
import sys

from AuditFieldWalk import png_size, digest
from CheckFieldHistogram import stats
from CheckFieldFlock import subject_detail

ROW=re.compile(r"FIELD_SWIM_DEPTH id=(\d+) frame=(\d+) mm=([\d.]+) iris=([\d.]+) measured=([\d.]+) "
               r"presented=([\d.]+) lens=([\d.]+) override=(\d) post=([\d.]+)")
LEAF=r'Tracing Screenshot "(ScreenShot\d+)" taken with size:'


def blur(ring,target):
    # 200 mm f/1.8. Thin-lens estimate in micrometres, not a pixel measurement.
    return 1000*200**2*abs(target-ring)/(1.8*target*(10*ring-200))


def readings(log):
    assert "GENESIS_ISLAND digest=84a44bd3" in log
    assert "FIELD_WALK PASS" in log and "FIELD_SWIM complete" in log
    assert "FIELD_RESTORED swim" in log and "FIELD_WALK distance=" in log
    assert not re.search("FIELD_WALK (FAIL|DEFER)|Fatal error|Ensure condition failed|LogPython: Error|Unhandled Exception",log)
    assert log.count("FIELD_LENS mm=")==log.count("FIELD_PRINT ok=1")==log.count("GENESIS_PHOTO position=")==3
    fish,=re.findall(r"FIELD_PAN id=(\d+)",log)
    assert f"WILDS_PATH kind=4 id={fish} " in log
    _,*takes=log.split("FIELD_SWIM begin=")
    assert len(takes)==3
    last=0
    baseline=[]
    applied=[]
    shutters=[]
    shutter_errors=[]
    changed=0
    for n,take in enumerate(takes):
        assert take.startswith(str(n)+"\n")
        preview,click=take.split(f"FIELD_SWIM shutter={n}\n")
        before,after=click.split("FIELD_LENS mm=")
        assert "FIELD_INPUT +LeftMouseButton" in before
        body=preview+before
        records=ROW.findall(body)
        assert len(records)>=48 and len(records)==body.count("FIELD_SWIM_DEPTH ")
        assert len(ROW.findall(before))==1
        tracked=re.findall(r"FIELD_SUBJECT species=(.+?) id=(\d+) retained=(\d)",body)
        assert tracked and all(t==("Stream trout",fish,"1") for t in tracked)
        assert body.count("FIELD_SUBJECT ")==len(tracked)
        for who,frame,mm,f,old,target,lens,valid,post in records:
            assert who==fish and int(frame)>last and float(mm)==200 and float(f)==1.8
            last=int(frame)
            old,target,lens,post=map(float,(old,target,lens,post))
            assert valid=="1" and abs(post-lens)<.001
            assert 30<=min(old,target,lens) and max(old,target,lens)<=750
            assert abs(lens-old)<=min(8.216,.04*old)+.00001
            baseline.append(blur(old,target))
            applied.append(blur(lens,target))
            changed+=abs(lens-old)>.001
        shutters.append(target)
        shutter_errors.append((baseline[-1],applied[-1]))
        print("Shutter",n,"estimated blur in micrometres",baseline[-1],"->",applied[-1])
        assert applied[-1]<=baseline[-1]+.5, "shutter focus regressed"
        assert applied[-1]<=30 or baseline[-1]>30, "shutter left the sharp range"
        subject,=re.findall(r"FIELD_PRESENTED id=(\d+) u=([-\d.]+) v=([-\d.]+)",before)
        assert subject[0]==fish
        receipt=re.match(r"200\.0 horizontal=10\.29 focusCm=([\d.]+) f=1\.80 bias=0\.00 kelvin=0",after)
        assert receipt and abs(float(receipt[1])-lens)<.051
        guide,=re.findall(LEAF,preview)
        image,=re.findall(LEAF,after.split("FIELD_PRINT ok=1")[0])
        hist,=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",after)
        yield guide,image,tuple(map(int,hist)),float(subject[1]),float(subject[2])
    assert max(shutters)-min(shutters)>1.
    assert any(a+.5<b for b,a in shutter_errors), "no shutter demonstrated improved depth"
    def p95(values):
        return sorted(values)[(95*len(values)-1)//100]
    print("Estimated blur in micrometres, P95",p95(baseline),"->",p95(applied),
          "above 30",sum(b>30 for b in baseline),"->",sum(a>30 for a in applied),
          "worse",sum(a>b for a,b in zip(applied,baseline)),"changed",changed,"of",len(applied))
    assert changed>=8 and p95(applied)<p95(baseline)
    assert sum(a>30 for a in applied)<=sum(b>30 for b in baseline)


def inspect(log,folder):
    seen=set()
    sizes=set()
    for guide,image,hist,u,v in readings(log):
        for leaf in (guide,image):
            path=folder/(leaf+".png")
            assert not path.is_symlink() and path.resolve().parent==folder.resolve()
            assert path.stat().st_size<=32*1024**2
            w,h=png_size(path)
            assert min(w,h)>=128 and w*h<=9*1024**2
            sizes.add((w,h))
            seen.add(digest(path))
        assert max(abs(u),abs(v)*w/h)<=.2101 and stats(path)==hist
    assert len(seen)==6 and len(sizes)==1
    subject_detail(log,folder,path,u,v,200.)
    print("PASS moving depth, shutter, histogram and review checks. Inspect actual fish, glare and edges separately.")


if __name__=="__main__":
    inspect(Path(sys.argv[1]).read_text(encoding="utf-8-sig",errors="replace"),Path(sys.argv[2]))
