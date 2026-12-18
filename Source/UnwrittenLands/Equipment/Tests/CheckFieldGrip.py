"""Compare settled hand landmarks and report transition lag, without assuming skin contact."""
import argparse
from pathlib import Path
import re


def read(file):
    s = file.read_text(encoding="utf-8-sig",errors="replace")
    assert "FIELD_WALK PASS" in s and "FIELD_WALK FAIL" not in s
    rows = re.findall(r"FIELD_FIT (held|raise|eye) Lcm=([\d.]+) Rcm=([\d.]+) indexButtonCm=([\d.]+) nearestGlassCm=([\d.]+)",s)
    assert [x[0] for x in rows]==(["held"]+["raise"]*6+["eye"])*2
    return [tuple(map(float,x[1:])) for x in rows]


def compare(before,after):
    ok=True
    for start,view in ((0,"third"),(8,"first")):
        for step,label in ((start,"held"),(start+7,"eye")):
            old = before[step]
            a,b,button,glass = after[step]
            print(view,label,"wrist cm",a,b,"button cm",old[2],"to",button,"glass cm",old[3],"to",glass)
            ok &= max(a,b)<=.5 and button<old[2] and glass>=3.
        for label,rows in (("baseline",before),("candidate",after)):
            transient = rows[start+1:start+7]
            print(view,label,"max wrist error in six raise samples, cm",max(max(x[:2]) for x in transient))
    assert ok,"A settled wrist missed, button distance did not improve or a finger approached the glass"
    print("PASS settled bone proxies only. No fingertip, skin or animation quality inference.")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("baseline",type=Path)
    p.add_argument("candidate",type=Path)
    a=p.parse_args()
    compare(read(a.baseline),read(a.candidate))
