"""Private -TetherRig -TetherReview -TetherTrial standalone exercise at 24 Hz."""
import argparse
from pathlib import Path
import re
from GrappleWalk import book_route


EDGE_SHOTS = (*range(1394,1415), 1426)


def route(low=False, third=False, landing=False, recall=False, edge=False, hold=False, through=False):
    if through and not hold:
        raise ValueError("Use --through with --hold")
    if hold and (low or landing or recall or edge):
        raise ValueError("Keep the continuous press route separate")
    if edge and (low or recall):
        raise ValueError("The edge sequence requires a successful handoff")
    if recall and (low or landing):
        raise ValueError("Recall precedes the step and cannot test its outcome")
    if landing and low:
        raise ValueError("A blocked handoff cannot test the deck drop")
    # Keep the player on the surveyed arrival clearing. The standard walk
    # would carry the character uphill before the station can be checked.
    seq = [book_route("menu","Wildwood").split("831:Input.+key W,")[0].rstrip(",")]
    def mark(t, name):
        seq.append(f"{t}:Genesis.BookRoute HookPier{name}")
    def tap(t,key,count=2):
        seq.extend((f"{t}:Input.+key {key}",f"{t+count}:Input.-key {key}"))
    def show(t):
        seq.append(f"{t}:Shot ShowUI")
    if low:
        mark(1120,"Low")  # The ordinary lift now comes from drawing at the landing.
    if not third:
        tap(1124,"V")
    tap(1152,"Six")
    if hold:
        mark(1160,"KeyAimDown")
        mark(1272,"KeyAimUp")
    else:
        tap(1160,"RightMouseButton",112)
    for t in (1164,1176,1186,1196,1202,1206):
        mark(t,"Aim")
    show(1208)
    if hold:
        # W starts below the lip. Exercise release during the supported
        # step and, separately, continued input through step completion.
        mark(1210,"KeyWindDown")
        mark(1240,"KeyStepDown")
        mark(1300 if through else 1294,"KeyStepUp")
        mark(1302,"KeyWindUp")
        for t in (1218,1242,1266,1284,1304):
            show(t)
        mark(1310,"Read")
        tap(1320,"Six")
        mark(1330,"Read")
        return ",".join(sorted(",".join(seq).split(","),key=lambda item:int(item.split(":")[0])))
    tap(1210,"LeftMouseButton")
    show(1218)
    tap(1220,"LeftMouseButton",43)
    show(1251)
    mark(1273,"Down")
    show(1284)
    mark(1298,"Read")
    tap(1304,"S",13)
    show(1315)
    show(1321)
    mark(1322,"Read")
    mark(1328,"Front")
    tap(1332,"LeftMouseButton",34)
    show(1350)
    # Leave a full second after braking. This includes the initial
    # ballistic rise and reloading before the eight-frame hold check.
    mark(1390,"Read")
    tap(1394,"W")
    if recall:
        tap(1394,"LeftMouseButton")
        tap(1394,"Seven")
        show(1398)
        mark(1426,"Read")
        tap(1454,"Six")
        mark(1474,"Read")
        show(1477)
        return ",".join(sorted(",".join(seq).split(","),key=lambda item:int(item.split(":")[0])))
    if not low:
        tap(1397,"Seven")
        tap(1401,"Six")
        tap(1405,"LeftMouseButton")
    if edge:
        for frame in EDGE_SHOTS:
            show(frame)
    else:
        show(1412)
    if landing:
        # On Pier146F the horizontal sweep finished during the frame 1412
        # shot. Prove the input lands inside the falling interval on replay.
        tap(1413,"Six")
        if not edge:
            show(1414)
    mark(1426,"Read")
    if low:
        # The failed step must leave the line intact. Lower to the original
        # bank, then deliberately release and recover normal walking.
        tap(1432,"S",65)
        show(1456)
        show(1490)
        mark(1502,"Read")
        show(1504)
        tap(1508,"Seven")
        tap(1530,"Six")
        mark(1550,"Read")
        show(1553)
    else:
        tap(1432,"Seven")
        tap(1454,"Six")
        mark(1474,"Read")
        show(1477)
    return ",".join(sorted(",".join(seq).split(","),key=lambda item:int(item.split(":")[0])))


def check_edge(text):
    # The logger's frame prefix and the CSV counter have different origins.
    # Join by the actual prefix of each shot command within this sequence.
    shots={}
    events={}
    for line in text.splitlines():
        prefix=re.match(r"^\[[^\]]+\]\[\s*(\d+)\]",line)
        if not prefix:
            continue
        tag=int(prefix[1])
        shot=re.search(r'CsvExecCommand : Shot ShowUI" \[Frame (\d+)\]',line)
        if shot and int(shot[1]) in EDGE_SHOTS:
            frame=int(shot[1])
            assert frame not in shots and tag not in shots.values()
            shots[frame]=tag
        for event in ("REEL_HANDOFF clear=1","REEL_STEP finished=1","REEL_READ grounded=1 deck=1 claimed=0"):
            if event in line:
                events.setdefault(event,[]).append(tag)
    assert tuple(shots)==EDGE_SHOTS
    assert all((shots[f+1]-shots[f])%1000==1 for f in range(1394,1414))
    start,=events.get("REEL_HANDOFF clear=1",[])
    end,=events.get("REEL_STEP finished=1",[])
    grounded=events.get("REEL_READ grounded=1 deck=1 claimed=0",[])
    by_tag={tag:f for f,tag in shots.items()}
    assert by_tag.get(start) in range(1394,1399)
    assert by_tag.get(end) in range(1409,1415)
    assert grounded and grounded[0]==shots[1426]
    return by_tag[start],by_tag[end]


def verify(text,low=False,third=False,landing=False,recall=False,edge=False,hold=False,through=False):
    assert "LogExit: Exiting" in text and "-TetherRig" in text
    assert not re.search(r"REGION_REJECT|Ensure condition failed|Fatal error|: Error:|REEL_REFUSED",text)
    commands=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',text)
    assert ",".join(f"{t}:{cmd}" for cmd,t in commands)==route(low,third,landing,recall,edge,hold,through)
    if edge:
        import sys
        sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"FreeGaze"))
        from GazePier import verify as verify_camera
        handoff,finish=check_edge(text)
        samples=verify_camera(text,third)
        endpoint,=(r for r in samples if r["finished"])
        assert endpoint["csv"]==finish
        print("Handoff and step end",handoff,finish,"eye and closest corner clearance (cm)",
              round(endpoint["gap"][0],3),round(min(endpoint["gap"][1:]),3))
    assert text.count("REEL_SITE base=")==text.count("REEL_START mass=")==1
    assert re.search(rf"REEL_SITE .* low={int(low)}\b",text)
    assert re.search(rf"TETHER_CUE .*cue=5 stage=3 .*first={int(not third)}\b",text)
    assert text.count("TETHER_STOW ")==text.count("TETHER_DRAW ")==1
    assert len(re.findall(r"TETHER_CUE .*cue=1 stage=2 ",text))==1
    opening=re.search(r"REEL_START mass=([\d.]+) paid=([\d.]+) slack=([\d.]+) reserve=([\d.]+)",text)
    assert opening
    mass,paid,slack,initial=map(float,opening.groups())
    rest=float(re.search(r"REEL_CLAIM .* rest=([-.\d]+)",text).group(1))
    assert abs(rest)<4
    assert 0<mass<250 and .7<slack<paid<=24 and initial==12000
    assert text.index("TETHER_DRAW ")<text.index("cue=5 stage=3 ")<text.index("REEL_START ")
    if hold:
        assert re.findall(r"REEL_KEY HookPierKey(\w+)",text)==[
            "AimDown","WindDown","StepDown","AimUp","StepUp","WindUp"]
        early=text.index('REEL_KEY HookPierKeyStepDown')
        assert text.index("REEL_INPUT held=1")<early<text.index("REEL_HANDOFF clear=1")
        adjacent=re.search(r"REEL_STEP kept=1 .*? feet=([-.\d]+)",text[early:text.index("REEL_HANDOFF clear=1")])
        assert adjacent and float(adjacent[1])<167
        transfer=["REEL_KEY HookPierKeyStepUp","REEL_STEP finished=1"]
        if through:
            transfer.reverse()
        events=["REEL_START ","REEL_INPUT held=1","REEL_HANDOFF clear=1",
                *transfer,"REEL_KEY HookPierKeyWindUp","TETHER_STOW "]
        assert all(text.count(e)==1 for e in events) and text.count("REEL_INPUT ")==1
        assert [text.index(e) for e in events]==sorted(text.index(e) for e in events)
        assert text.count("REEL_HANDOFF ")==1 and text.count("REEL_READ ")==2
        assert text.count("REEL_READ grounded=1 deck=1 claimed=0")==2
        assert text.index("REEL_KEY HookPierKeyWindUp")<text.index("REEL_READ ")<text.index("TETHER_STOW ")<text.rindex("REEL_READ ")
        assert "REEL_STEP kept=" not in text[text.index("REEL_HANDOFF "):]
    if recall:
        edge=text.index('CsvExecCommand : Input.+key Seven" [Frame 1394]')
        assert "REEL_HANDOFF " not in text and "REEL_STEP finished=" not in text
        assert text.count("REEL_RECALL cue=6 stage=4")==1
        assert edge<text.index("REEL_RECALL cue=6 stage=4")<text.index("TETHER_STOW ")
        # CSV commands can precede the actual input edge by one update.
        # Only the previous brake may still be serviced before recall.
        assert not re.search(r"REEL_STEP kept=.*(?:wind=1|lower=1)",text[edge:])
        assert "REEL_STEP kept=" not in text[text.index("REEL_RECALL cue=6 stage=4"):]
    else:
        assert text.index("REEL_HANDOFF ")<text.index("TETHER_STOW ")
        assert text.count("REEL_HANDOFF ")==1
    phases=[[],[],[],[],[],[]]
    marks=[]
    last=0.
    for line in text.splitlines():
        if "REEL_READ " in line:
            marks.append(tuple(map(int,re.search(r"grounded=(\d) deck=(\d) claimed=(\d)",line).groups())))
        if "REEL_STEP kept=" not in line:
            continue
        row={k:float(v) for k,v in re.findall(r"(\w+)=([-.\d]+)",line.split("REEL_STEP ")[1])}
        assert row["kept"]==1
        if row["result"]!=2:
            # A swept floor can reject the very last lowering increment.
            # Only accept this at the foot of the pier, before manual release.
            assert low and len(marks) in (4,5) and row["result"]==1 and abs(row["feet"]-rest)<4
        assert row["input"]>=last and row["reserve"]>=0
        assert abs(initial-row["reserve"]-row["input"])<.001
        assert 0<=row["force"]<=3200 and row["paid"]>=.5199
        last=row["input"]
        if hold:
            assert row["wind"]==1 and row["lower"]==0 and row["focus"]==1 and not marks
        assert len(marks)<(6 if low else 4)
        assert row["wind"]+row["lower"]<=1 and row["focus"]==1
        phases[len(marks)].append(row)
    if hold:
        assert len(phases[0])>=24 and phases[0][-1]["feet"]>=166
        assert last>=mass*9.80*(phases[0][-1]["feet"]-1.)*.01
        print("PASS one press to deck","held step" if through else "released during step",len(phases[0]),"steps",last,"J",marks)
        return
    assert len(marks)==(6 if low else 5) and all(m==(0,0,1) for m in marks[:3])
    assert sum(row["wind"] for row in phases[0])>=36 and last>0
    assert any(row["lower"] for row in phases[1]) and any(row["wind"] for row in phases[2])
    for group in (phases[0],phases[2]):
        assert len(group)>=8 and all(not r["wind"] and not r["lower"] for r in group[-8:])
        assert max(r["paid"] for r in group[-8:])-min(r["paid"] for r in group[-8:])<.0001
        assert max(r["feet"] for r in group[-8:])-min(r["feet"] for r in group[-8:])<4.
    above=[p[-1]["feet"] for p in phases[:3]]
    assert 25<above[0]<145 and above[1]<above[0]-10 and above[2]>152
    assert phases[0][0]["paid"]>paid-.05
    assert phases[0][-1]["paid"]<paid-slack
    assert phases[1][-1]["paid"]>phases[0][-1]["paid"]+.1
    assert phases[2][-1]["paid"]<phases[1][-1]["paid"]-.1
    assert all(abs(r["feet"]-rest)<1. for r in phases[0] if r["paid"]>paid-slack+.01)
    # The ledger must account for at least the gain in gravitational
    # potential energy from the initially stationary pawn, allowing 1 cm
    # for reporting and a variable fractional contact step.
    assert last>=mass*9.80*(above[2]-1.)*.01
    if recall:
        assert marks[3:]==[(1,0,0),(1,0,0)]
        assert all(row["input"]==phases[2][-1]["input"] for row in phases[3])
        print("PASS recall during step request",above,"cm",last,"J",marks[-1])
        return
    if low:
        assert "REEL_HANDOFF clear=0" in text and "REEL_HANDOFF clear=1" not in text
        assert marks[3:]==[(0,0,1),(0,0,1),(1,0,0)]
        drop=phases[4]
        assert len(drop)>=60 and sum(r["lower"] for r in drop)>=60
        assert drop[0]["feet"]>150 and abs(drop[-1]["feet"]-rest)<4
        assert drop[-1]["paid"]>drop[0]["paid"]+1.4
        assert all(-125<=r["vz"]<=25 for r in drop)
        readings=re.findall(r"REEL_FOOT walkable=(\d) island=(\d) gap=([-.\d]+) vz=([-.\d]+)",text)
        assert len(readings)==6 and all(w==i=="1" and 0<=float(gap)<6 for w,i,gap,v in readings[-2:])
        assert abs(float(readings[-1][3]))<1
        assert re.search(r"REEL_READ grounded=0 deck=0 claimed=1[^\n]*\n(?:(?!REEL_READ).)*?Input\.\+key Seven.*?cue=6 stage=4.*?TETHER_STOW",text,re.S)
    else:
        assert "REEL_HANDOFF clear=1" in text and "REEL_STEP finished=1" in text
        assert marks[3:]==[(1,1,0),(1,1,0)]
        if landing:
            events=["REEL_STEP finished=1","REEL_LANDING pending=1 draw=1 deck=0",
                    "REEL_LANDING pending=0 draw=0 deck=1","TETHER_STOW "]
            assert all(text.count(event)==1 for event in events)
            offsets=[text.index(event) for event in events]
            assert offsets==sorted(offsets)
    print("PASS low roof" if low else "PASS field hoist",above,"cm",last,"J",marks[-1])


if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--low",action="store_true")
    p.add_argument("--third",action="store_true")
    p.add_argument("--hold",action="store_true")
    p.add_argument("--through",action="store_true",help="With --hold, keep W down until the step finishes")
    p.add_argument("--landing",action="store_true")
    p.add_argument("--recall",action="store_true")
    p.add_argument("--edge",action="store_true",help="Require -ReelEdge -TetherReview camera and capture evidence for the handoff and landing")
    p.add_argument("--log",type=Path)
    a=p.parse_args()
    if a.log:
        verify(a.log.read_text(errors="replace"),a.low,a.third,a.landing,a.recall,a.edge,a.hold,a.through)
    else:
        print(route(a.low,a.third,a.landing,a.recall,a.edge,a.hold,a.through))
