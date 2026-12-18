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


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    p.add_argument("folder",type=Path)
    args=p.parse_args()
    inspect(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.folder)
