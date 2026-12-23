"""Check the owner's wide-angle, handling and distant focus regression route."""
import argparse
from pathlib import Path
import re

from AuditFieldWalk import evidence
from CheckFieldHistogram import stats
from CheckFieldPrints import measure
from CheckFieldViews import check


def inspect(source,folder):
    assert source.count("FIELD_CLARITY PASS")==1 and "FIELD_RESTORED finder" in source
    prints=evidence(source,folder)
    assert len(prints)==7 and len(check(source))==7
    hands=re.findall(r"FIELD_GLASS (\w+) hand=([lr]) gapCm=([\d.]+)",source)
    assert [(stage,side) for stage,side,_ in hands]==[(stage,s) for stage in ("front","side","eye") for s in "lr"]
    print("Front-glass joint clearance in cm",hands)
    lens=re.findall(r"FIELD_LENS mm=([\d.]+) horizontal=[\d.]+ focusCm=([\d.]+)",source)
    assert [float(k) for k,_ in lens]==[24.,29.,99.,99.,99.,99.,24.]
    _,near,manual,far,lowered,raised,_=[float(v) for k,v in lens]
    print("Focus distances in cm",lens)
    assert abs(manual-max(30.,near/1.4))<.2
    assert far>2*manual and lowered<.6*far and abs(raised-far)<.1*far
    hist=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",source)
    assert len(hist)==len(prints)
    gradients=[]
    for (path,_,_),row in zip(prints,hist):
        assert stats(path)==tuple(map(int,row))
        gradients.append(measure(path)[2])
    # Stable composition and settings, with only the focus mode changed.
    assert min(gradients[3],gradients[5])>1.25*gradients[2], "No clear telephoto detail recovery"
    print("PASS manual distance retained across zoom, refocus, near/far tracking and verified PNG detail")
    assert min(float(gap) for _,_,gap in hands)>1., "A finger joint is too close to the front glass"
    print("PASS joint clearance. Inspect the controls, skin contact and wide-angle corners separately.")


def ring_readings(source,near,step):
    # Read the last settled result before each finder grab. Intermediate
    # taps may be visible during the turn and must not satisfy a check.
    pending=source
    for label,expected in (("coarse",2),("band",0),("near",4),("far",3),("return",0)):
        segment,pending=pending.split("FIELD_GUIDE "+label,1)
        log=re.findall(r"FIELD_RING cue=(\d+) lens=([\d.]+) centre=([\d.]+)",segment)
        assert len(log)>=2
        for cue,focus,centre in log[-2:]:
            assert int(cue)==expected and abs(float(centre)-near)<.01
            if label=="coarse":
                assert abs(float(focus)-near/1.4)<.01
            elif label in ("band","return"):
                assert abs(float(focus)-step)<.001
            else:
                assert float(focus)<step if label=="near" else float(focus)>near
        assert 'Tracing Screenshot "' in pending.split("FIELD_GUIDE ",1)[0]


def fine_readings(source):
    assert "FIELD_WALK PASS" in source and "FIELD_RESTORED fine" in source
    assert not re.search("FIELD_WALK (FAIL|DEFER)|Fatal error|Ensure condition failed|LogPython: Error",source)
    (near,step),=re.findall(r"FIELD_FINE near=([\d.]+) step=([\d.]+)",source)
    near,step=float(near),float(step)
    assert 100.<near<300. and near/1.025<step<near
    blur=200.**2*(near-step)/(1.8*step*(10.*near-200.))
    assert .0149<blur<.0151
    if "-FieldAssist" in source:
        ring_readings(source,near,step)
    parts=source.split("FIELD_LENS ")[1:]
    assert len(parts)==3 and source.count("FIELD_PRINT ok=1")==3
    poses=set()
    for part,target in zip(parts,(near,near/1.4,step)):
        assert "FIELD_PRINT ok=1" in part
        capture=part.split("FIELD_PRINT ok=1",1)[0]
        lens=re.match(r"mm=200\.0 horizontal=10\.29 focusCm=([\d.]+) f=1\.80 bias=0\.00 kelvin=0",capture)
        assert lens and abs(float(lens[1])-target)<.06
        pose,=re.findall(r"GENESIS_PHOTO position=(.+) fov=10\.29",capture)
        poses.add(pose)
        yield capture
    assert len(poses)==1


def inspect_fine(source,folder):
    from AuditFieldWalk import png_size
    from CheckFieldReview import verify_preview
    import numpy as np
    files,detail=[],[]
    for capture in fine_readings(source):
        leaf,=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',capture)
        file=folder/(leaf+".png")
        assert file.resolve().parent==folder.resolve() and not file.is_symlink()
        assert file.stat().st_size<=32*1024**2
        w,h=png_size(file)
        assert min(w,h)>=128 and w*h<=9*1024**2
        row,=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",capture)
        assert stats(file)==tuple(map(int,row))
        y=measure(file)[0]
        centre=y[7*h//16:9*h//16,3*w//8:5*w//8]
        detail.append(sum(np.abs(np.diff(centre,axis=i)).mean() for i in (0,1)))
        files.append(file)
    assert len(set(files))==3 and len({png_size(f) for f in files})==1
    verify_preview(source,folder,files,files[-1])
    print("Central gradient, auto / coarse / fine",detail)
    assert min(detail[0],detail[2])>1.25*detail[1],"No distinct detail advantage over coarse focus"
    print("PASS 200 mm fine adjustment. Inspect the sand and focus labels separately.")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    p.add_argument("folder",type=Path)
    p.add_argument("--fine",action="store_true")
    args=p.parse_args()
    (inspect_fine if args.fine else inspect)(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.folder)
