"""One solo Workshop session on a fresh editor BookRoute profile, 24 Hz."""
import argparse
import re
from pathlib import Path

def route(field=False):
    steps = ["250:Genesis.BookRoute Enter"]
    def tap(frame, action):
        steps.append(f"{frame}:Genesis.BookRoute Bench{action}")
    for frame,name in ((395,"Open"),(418,"Enter"),(465,"Refit"),(480,"Frame"),
                       (487,"Load"),(500,"Frame"),(508,"Plate"),(525,"Gears"),
                       (536,"Frame"),(546,"Confirm"),(556,"Frame"),(564,"Confirm"),
                       (574,"Load"),(587,"Frame"),(680,"Frame")):
        tap(frame,name)
    # Drum, braid, then restore both, restore the gear pair and retry.
    # The stock cord may be in either loose tray position after returning it.
    for i,part in enumerate(("Drum","Cord","Drum","Cord","Gears")):
        f=700+i*48
        tap(f,part)
        tap(f+10,"Confirm")
        tap(f+20,"Confirm")
        tap(f+32,"Frame")
    for f,name in ((950,"Load"),(965,"Frame"),(975,"Gears"),(986,"Confirm"),
                   (996,"Confirm"),(1010,"Back"),(1026,"Exit")):
        tap(f,name)
    for f,k in ((1050,"K"),(1100,"L")):
        steps.extend([f"{f}:Input.+key {k}",f"{f+2}:Input.-key {k}"])
    tap(1190,"Open")
    tap(1220,"Enter")
    tap(1250,"Refit")
    tap(1270,"Frame")
    tap(1290,"Exit")
    if field:
        import GrappleWalk
        tap(1330,"Open")
        # A saved pause menu enables Continue and confirms travel with Cancel selected.
        steps.append("1345:Genesis.BookRoute Down")
        for command in GrappleWalk.route().split(","):
            frame, action = command.split(":", 1)
            if frame=="408":
                steps.append("1520:Genesis.BookRoute Down")
            steps.append(f"{int(frame)+1150}:{action}")
    return ",".join(steps)

def verify(text, field=False):
    assert "LogExit: Exiting" in text
    assert not re.search(r"REGION_REJECT|Ensure condition failed|Fatal error|: Error:",text)
    expected=re.findall(r"Genesis.BookRoute (Bench\w+)",route(field))
    seen=re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)",text)
    assert seen==[(cmd,"1") for cmd in expected], seen
    opened=re.findall(r"REEL_OPEN device=(\d+) revision=(\d+) energy=([.\d]+)",text)
    assert len(opened)==2 and opened[0][0]==opened[1][0], opened
    rows=[dict(re.findall(r"(\w+)=([\d.]+)",s)) for s in re.findall(r"REEL_BENCH ([^\n]+)",text)]
    assert len(rows)==10,rows
    left=float(opened[0][2])
    rev=int(opened[0][1])
    for row in rows:
        assert row["device"]==opened[0][0]
        rev+=int(row["fit"])
        assert int(row["revision"])==rev
        left-=float(row["input"])
        assert abs(left-float(row["remaining"]))<.0001
    pulls=[r for r in rows if r["fit"]=="0"]
    assert [float(r["load"]) for r in pulls]==[2100.]*3
    assert [float(r["travel"]) for r in pulls]==[0.,.5,0.]
    assert float(pulls[1]["input"])>1050.
    assert [(r["driver"],r["driven"],r["drum"],r["cord"]) for r in pulls]==[
        ("30","60","10","20"),("18","72","10","20"),("30","60","10","20")]
    assert rows[3]["drum"]=="11" and rows[4]["cord"]=="23"
    assert opened[1][1]==str(rev) and abs(float(opened[1][2])-left)<.0001
    assert "REEL_RESTORE " in text
    disk = re.findall(r"REEL_DISK device=(\d+) revision=(\d+) parts=9 energy=([.\d]+) exact=1",text)
    assert opened[1] in disk, disk
    if field:
        import GrappleWalk
        drawn=re.findall(r"REEL_DRAW device=(\d+) revision=(\d+) reach=24\.0000 diameter=0\.00100 reduction=4\.000 energy=([.\d]+)",text)
        assert len(drawn)==1 and drawn[0][:2]==opened[1][:2] and abs(float(drawn[0][2])-left)<.0001, drawn
        GrappleWalk.verify(text)
    print("PASS",rev,"revisions",left,"J",opened)

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--log",type=Path)
    p.add_argument("--field",action="store_true")
    args=p.parse_args()
    if args.log: verify(args.log.read_text(errors="replace"),args.field)
    else: print(route(args.field))
