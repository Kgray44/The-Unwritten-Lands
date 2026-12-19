"""Private -TetherRig -TetherReview -TetherTrial standalone exercise at 24 Hz."""
import argparse
from pathlib import Path
import re
from GrappleWalk import book_route


def route(low=False, third=False):
    # Keep the player on the surveyed arrival clearing. The standard walk
    # would carry the character uphill before the station can be checked.
    seq = [book_route("menu","Wildwood").split("831:Input.+key W,")[0].rstrip(",")]
    def mark(t, name):
        seq.append(f"{t}:Genesis.BookRoute HookPier{name}")
    def tap(t,key,count=2):
        seq.extend((f"{t}:Input.+key {key}",f"{t+count}:Input.-key {key}"))
    def show(t):
        seq.append(f"{t}:Shot ShowUI")
    mark(1120,"Low" if low else "")
    if not third:
        tap(1124,"V")
    tap(1152,"Six")
    tap(1160,"RightMouseButton",112)
    for t in (1164,1176,1186,1196,1202,1206):
        mark(t,"Aim")
    show(1208)
    tap(1210,"LeftMouseButton")
    show(1218)
    tap(1220,"LeftMouseButton",43)
    show(1251)
    mark(1273,"Down")
    show(1284)
    mark(1298,"Read")
    tap(1304,"S",13)
    mark(1322,"Read")
    mark(1328,"Front")
    tap(1332,"LeftMouseButton",34)
    show(1350)
    mark(1376,"Read")
    tap(1380,"W")
    if not low:
        tap(1383,"Seven")
        tap(1387,"Six")
        tap(1391,"LeftMouseButton")
    show(1398)
    mark(1412,"Read")
    tap(1418,"Seven")
    tap(1440,"Six")
    mark(1460,"Read")
    show(1463)
    return ",".join(sorted(",".join(seq).split(","),key=lambda item:int(item.split(":")[0])))


def verify(text,low=False,third=False):
    assert "LogExit: Exiting" in text and "-TetherRig" in text
    assert not re.search(r"REGION_REJECT|Ensure condition failed|Fatal error|: Error:|REEL_REFUSED",text)
    commands=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',text)
    assert ",".join(f"{t}:{cmd}" for cmd,t in commands)==route(low,third)
    assert text.count("REEL_SITE base=")==text.count("REEL_START mass=")==1
    assert re.search(rf"REEL_SITE .* low={int(low)}\b",text)
    assert re.search(rf"TETHER_CUE .*cue=5 stage=3 .*first={int(not third)}\b",text)
    assert text.count("TETHER_STOW ")==text.count("TETHER_DRAW ")==1
    assert len(re.findall(r"TETHER_CUE .*cue=1 stage=2 ",text))==1
    initial=float(re.search(r"REEL_START .*reserve=([\d.]+)",text)[1])
    phases=[[],[],[],[],[],[]]
    marks=[]
    last=0.
    for line in text.splitlines():
        if "REEL_READ " in line:
            marks.append(tuple(map(int,re.search(r"grounded=(\d) deck=(\d) claimed=(\d)",line).groups())))
        if "REEL_STEP kept=" not in line:
            continue
        row={k:float(v) for k,v in re.findall(r"(\w+)=([-.\d]+)",line.split("REEL_STEP ")[1])}
        assert row["kept"]==1 and row["result"]==2
        assert row["input"]>=last and row["reserve"]>=0
        assert abs(initial-row["reserve"]-row["input"])<.001
        assert 0<=row["force"]<=3200 and row["paid"]>=.5199
        last=row["input"]
        phases[len(marks)].append(row)
    assert len(marks)==5 and all(m==(0,0,1) for m in marks[:3])
    assert sum(row["wind"] for row in phases[0])>=36 and last>0
    assert any(row["lower"] for row in phases[1]) and any(row["wind"] for row in phases[2])
    for group in (phases[0],phases[2]):
        assert len(group)>=8 and all(not r["wind"] and not r["lower"] for r in group[-8:])
        assert max(r["paid"] for r in group[-8:])-min(r["paid"] for r in group[-8:])<.0001
        assert max(r["feet"] for r in group[-8:])-min(r["feet"] for r in group[-8:])<4.
    above=[p[-1]["feet"] for p in phases[:3]]
    assert 25<above[0]<145 and above[1]<above[0]-10 and above[2]>152
    if low:
        assert "REEL_HANDOFF clear=0" in text and "REEL_HANDOFF clear=1" not in text
        assert marks[3:]==[(0,0,1),(1,0,0)]
    else:
        assert "REEL_HANDOFF clear=1" in text and "REEL_STEP finished=1" in text
        assert marks[3:]==[(1,1,0),(1,1,0)]
    print("PASS private pier",above,"cm",last,"J",marks[-1])


if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--low",action="store_true")
    p.add_argument("--third",action="store_true")
    p.add_argument("--log",type=Path)
    a=p.parse_args()
    if a.log:
        verify(a.log.read_text(errors="replace"),a.low,a.third)
    else:
        print(route(a.low,a.third))
