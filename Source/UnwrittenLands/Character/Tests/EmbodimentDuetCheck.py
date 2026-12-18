"""Compare two complete Windward duet films. All distances in cm."""
import argparse
from pathlib import Path
import re
import numpy as np


def read(path):
    data=path.read_text(encoding="utf-8-sig")
    assert "EMBODY_DUET PASS frames=168" in data and "Log file closed" in data
    assert not re.search("EMBODY_DUET (FAIL|DEFER)|LogPython: Error|Fatal error|Ensure condition failed",data)
    cmd,=re.findall(r"LogInit: Command Line: (.+)",data)
    flags={s.lower() for s in cmd.split() if s.startswith("-") and not s.lower().startswith(("-abslog=","-execcmds="))}
    assert {"-fps=24","-benchmark","-explorershots","-companiontest"}<=flags
    assert len(re.findall(r'Tracing Screenshot "ScreenShot\d+"',data))==168
    rows=np.array([[float(x) for x in line.split()] for line in re.findall(
        r"EMBODY_DUET_FRAME ([^\r\n]+)",data)])
    assert rows.shape==(241,44) and np.isfinite(rows).all()
    assert np.array_equal(rows[:,0],np.arange(-6,235))
    return flags,rows


def report(rows):
    for name,lo,hi in (("High five",0,60),("Handshake",77,162),("Interrupt",181,235)):
        block=rows[(rows[:,0]>=lo)&(rows[:,0]<hi)]
        arms=block[:,4:].reshape(-1,4,10)
        gap=block[:,2:4]
        pose=arms[:,:2]
        palm=pose[:,:,:3]
        speed=np.linalg.norm(np.diff(palm,axis=0),axis=2)
        near=(gap<6.).all(axis=1)
        assert near.any() and gap.min()>2.8 and gap[-1].min()>18.
        wrist=pose[near,:,3]
        elbow=pose[near,:,2]-pose[near,:,4]
        print(name,"near frames",near.sum(),"first/last",block[near,0][[0,-1]],"min centre gap",gap.min())
        print("Median wrist angle (deg)",round(np.median(wrist),1),"palm above elbow",round(np.median(elbow),2),
              "peak step",round(speed.max(),2),"at frame",int(block[np.unravel_index(speed.argmax(),speed.shape)[0]+1,0]))
        print("Head X range",np.round(np.ptp(pose[:,:,8],axis=0),2),"free wrist X range",np.round(np.ptp(pose[:,:,6],axis=0),2))
        print("Peak wrist bend (deg)",np.round(pose[:,:,3].max(axis=0),1),"at",block[pose[:,:,3].argmax(axis=0),0])


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("before",type=Path)
    cli.add_argument("after",type=Path,nargs="?")
    args=cli.parse_args()
    flags,a=read(args.before)
    report(a)
    if args.after:
        second,b=read(args.after)
        assert flags==second
        for frame in (0,77,181):
            def cue(rows):
                positive=rows[(rows[:,0]>=frame)&(rows[:,1]>=0.)][0]
                return positive[0]/24.-positive[1]
            assert abs(cue(a)-cue(b))<.002
        report(b)
        print("Matched cue times and complete films. Inspect the rendered hands separately.")
