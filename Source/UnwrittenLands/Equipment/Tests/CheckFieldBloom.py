"""Compare real private Field Camera photos of one visible flower head."""
import argparse
from pathlib import Path
import re

import numpy as np

from AuditFieldWalk import png_size, digest
from CheckFieldHistogram import stats
from CheckFieldPrints import measure


def readings(log):
    assert log.count("FIELD_WALK PASS")==log.count("FIELD_STEM PASS")==1
    assert "FIELD_RESTORED bloom" in log and "FIELD_WALK distance=" in log
    assert not re.search("FIELD_WALK (FAIL|DEFER)|Fatal error|Ensure condition failed|LogPython: Error|Unhandled Exception",log)
    assert log.count("FIELD_LENS mm=")==log.count("FIELD_PRINT ok=1")==4
    parts=re.split(r"FIELD_STEM (\w+) expectedCm=([\d.]+)",log)
    assert parts[1::3]==["wide","bloom","behind","return"]
    assert len(set(parts[2::3]))==1
    expected=float(parts[2])
    assert 30.<=expected<=500.
    poses=set()
    for i,part in enumerate(parts[3::3]):
        prior=parts[3*i].split("FIELD_PRINT ok=1")[-1]
        samples=re.findall(r"FIELD_BLOOM cm=([\d.]+) surface=([\d.]+) manual=(\d)",prior)
        assert samples
        head,surface,manual=samples[-1]
        assert manual==str(int(i==2)) and 30.<=float(head)<=500. and float(head)<float(surface)
        assert abs(float(head)-expected)<2.
        label,shot=part.split("FIELD_LENS mm=")
        live,=re.findall(r"FIELD_STEM_SHUTTER cm=([\d.]+) manual=(\d)",label)
        assert live[1]==manual and 30.<=float(live[0])<=500. and abs(float(live[0])-float(head))<.2
        capture=shot.split("FIELD_PRINT ok=1",1)[0]
        lens=re.match(r"([\d.]+) horizontal=([\d.]+) focusCm=([\d.]+) f=4\.00 bias=0\.00 kelvin=0",capture)
        assert lens and float(lens[1])==(125. if i else 50.)
        assert abs(float(lens[2])-(16.39 if i else 39.60))<.02
        target=float(live[0])*(1.4 if i==2 else 1.)
        assert abs(float(lens[3])-target)<.2
        pose,=re.findall(r"GENESIS_PHOTO position=(.+) fov=",capture)
        poses.add(pose)
        guide,=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',label)
        png,=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',capture)
        hist,=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",part)
        yield guide,png,tuple(map(int,hist))
    assert len(poses)==1


def inspect(log,folder):
    detail=[]
    seen=set()
    sizes=set()
    for guide,leaf,hist in readings(log):
        for name in (guide,leaf):
            photo=folder/(name+".png")
            assert not photo.is_symlink() and photo.resolve().parent==folder.resolve()
            assert photo.stat().st_size<=32*1024**2
            w,h=png_size(photo)
            assert min(w,h)>=128 and w*h<=9*1024**2
            sizes.add((w,h))
            seen.add(digest(photo))
        assert stats(photo)==hist
        y=measure(photo)[0]
        r=min(w,h)//14
        centre=y[h//2-r:h//2+r,w//2-r:w//2+r]
        detail.append(sum(np.abs(np.diff(centre,axis=i)).mean() for i in (0,1)))
    assert len(seen)==8 and len(sizes)==1
    print("Centre detail for wide, head, behind, refocused",detail)
    assert min(detail[1],detail[3])>detail[2]*1.20
    print("PASS local central detail recovery. Inspect petal edges, stem sway and focus labels separately.")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("folder",type=Path)
    args=parser.parse_args()
    inspect(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.folder)
