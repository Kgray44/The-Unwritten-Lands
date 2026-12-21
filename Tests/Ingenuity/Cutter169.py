"""Real Shift+8 and LMB or E through BookRoute. No machine edits here."""
from pathlib import Path
import math
import re
import runpy


def route(case="cut"):
    if case not in ("cut", "cutwire", "jumper", "inspect", "grass"):
        raise ValueError(case)
    ui = Path(__file__).resolve().parents[1] / "WayfinderII"
    events = []
    if case == "jumper":
        for cmd in runpy.run_path(str(ui / "LitLoop.py"))["route"]().split(","):
            if cmd.endswith(" BenchReachFront"):
                break
            events.append(cmd)
        if not events[-1].endswith(" BenchReachIdle"):
            raise ValueError("changed unpowered jumper route")
    else:
        base = runpy.run_path(str(ui / "RollRoute.py"))["route"]
        for cmd in base("bundle" if case in ("cut", "inspect", "grass") else "single").split(","):
            if cmd.endswith(" BenchRollStart"):
                break
            events.append(cmd)
        if not events[-1].endswith(" BenchWalkKeyViewUp"):
            raise ValueError("changed pickup route")
    now = int(events[-1].split(":")[0]) + 42

    def event(name, gap=12):
        nonlocal now
        events.append(f"{now}:Genesis.BookRoute Bench{name}")
        now += gap

    def aim(where):
        # First-person eye offset follows the new yaw. After looking across
        # the cut, converge on the short middle section before asking Delete.
        for _ in range(10 if where in ("First", "Second") else 4):
            if case == "grass" and where in ("Start", "Finish"):
                event("RollStart" if where == "Start" else "RollEnd", 7)
            else:
                event("Snip" + where, 7)

    def press(code):
        event(code+"Down", 2)
        event(code+"Up")

    def read():
        event("SnipRead", 6)

    if case != "jumper":
        aim("Start")
        event("RollTap")
        aim("Finish")
        event("RollTap")
        press("RollCut")
        press("WalkKeyCancel")
    event("SnipOff")
    if case == "grass":
        press("SnipCrouch")
        event("Frame", 24)
        event("SnipLow")
    if case == "inspect":
        aim("Middle")
        event("SnipReadFree")
        event("Frame", 16)
        press("RollNext")
        event("SnipReadFree")
        press("SnipDelete")
        event("SnipReadFree")
        event("Frame", 16)
        press("SnipKeep")
        event("SnipReadFree")
        press("SnipDelete")
        event("SnipReadFree")
        press("SnipYes")
        event("SnipEmpty")
        event("Frame", 16)
        return ",".join(events)
    event("SnipShiftDown", 4)
    press("SnipEight")
    event("SnipShiftUp", 16)
    event("SnipOn")
    if case == "jumper":
        aim("Jumper")
        read()
        press("SnipDelete")
        read()
        press("SnipKeep")
        read()
        event("Frame", 16)
        event("SnipTap", 5)
        event("Frame", 15)
        aim("First")
        read()
        event("Frame", 16)
        aim("Second")
        read()
        press("SnipDelete")
        read()
        # Confirm after aiming at the other post must not remove either end.
        aim("First")
        press("SnipYes")
        read()
        aim("Second")
        press("SnipDelete")
        read()
        event("Frame", 16)
        press("SnipYes")
        aim("First")
        read()
    else:
        aim("First")
        read()
        event("Frame", 16)
        event("SnipTap", 5)
        event("Frame", 16)
        aim("Second")
        read()
        press("WalkKeyUse")
        aim("Second")
        read()
        if case in ("cut","grass"):
            press("RollNext")
            read()
        press("SnipDelete")
        read()
        event("Frame", 16)
        press("SnipKeep")
        read()
        press("SnipDelete")
        read()
        aim("First")
        # Yes must not migrate to a neighbouring section or survive re-aim.
        press("SnipYes")
        read()
        aim("Second")
        press("SnipDelete")
        read()
        press("SnipYes")
        aim("Second")
        read()
        event("Frame", 16)
    press("WalkKeyCancel")
    event("SnipOff")
    return ",".join(events)


def demand(ok, label):
    if not ok:
        raise ValueError(label)


def fields(text):
    data = {}
    for token in text.strip().split():
        k, val = token.split("=")
        demand(k not in data, "duplicate field")
        data[k] = float(val) if k in ("metres", "area0", "direct") else int(val)
    return data


def posts(row):
    return tuple(row.get(k, -1) for k in ("a", "pinA", "b", "pinB"))


def retained(original, pair):
    a, pin_a, b, pin_b = posts(original)
    demand(a > 0 and b > 0 and a != b and pin_a in (0, 1) and pin_b in (0, 1), "invalid original posts")
    demand(posts(pair[0]) == (a, pin_a, 0, 0) and pair[0].get("stud") == a and
           posts(pair[1]) == (0, 0, b, pin_b) and pair[1].get("stud") == b, "changed post or joined offcut")


def verify(text, case="cut"):
    demand("LogExit: Exiting." in text and not re.search(
        r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text), "unclean session")
    expected = route(case)
    events = list(re.finditer(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text))
    demand(",".join(f"{m[2]}:{m[1]}" for m in events) == expected, "different controls")
    demand(re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text) ==
           [(k,"1") for k in re.findall(r"Genesis.BookRoute (Bench\w+)", expected)], "rejected input")
    reads = []
    for i, mark in enumerate(events):
        chunk = text[mark.end():events[i+1].start() if i+1 < len(events) else None]
        views = re.findall(r"SNIP_VIEW ([^\r\n]+)", chunk)
        pieces = [fields(r) for r in re.findall(r"SNIP_PIECE ([^\r\n]+)", chunk)]
        if not mark[1].endswith(" BenchSnipReadFree" if case=="inspect" else " BenchSnipRead"):
            demand(not views and not pieces, "out of order observation")
            continue
        demand(len(views)==1, "missing tool view")
        v = fields(views[0])
        demand(v["tool"] > 0 and v["ticket"] > 0 and len(pieces)==v["runs"], "invalid read")
        demand(len({p["id"] for p in pieces})==len(pieces), "duplicate section")
        for n,p in enumerate(pieces):
            demand(p["slot"]==n and p["id"]>0 and p["revision"]>0 and p["clips"]==0 and
                   math.isfinite(p["metres"]) and p["metres"]>0 and p["area0"] in (.5,.86,2.5),
                   "unmeasured piece")
        reads.append((v,pieces))
    demand(len({v["tool"] for v,_ in reads})==1 and len({v["ticket"] for v,_ in reads})==len(reads),
           "stale or changed tool")
    if case=="inspect":
        demand(len(reads)==5 and text.count("SNIP_EMPTY runs=0")==1 and "CUTTER_DRAW" not in text,
               "missing hands-free inspection or removal")
        for i,(v,pieces) in enumerate(reads):
            demand(len(pieces)==1 and pieces==reads[0][1] and not v["wires"], "section changed")
            piece=pieces[0]
            demand(piece["count"]>1 and v["core"]==(1 if not i else 2) and
                   all(v[k]==piece[k] for k in ("id","revision","metres","clips")) and
                   v["quoted"]==int(i in (2,4)), "wrong selection or quote")
        return reads[0][0]["metres"]
    if case=="jumper":
        demand(len(reads)==9, "missing post cutter stage")
        original = reads[0][0]
        demand(original["jumper"]>0 and original["id"]==(1<<61)|original["jumper"] and
               math.isfinite(original["direct"]) and original["direct"]>0, "wrong initial post wire")
        for i,(v,pieces) in enumerate(reads[:3]):
            demand(posts(v)==posts(original) and not pieces and v["wires"]==1 and v["quoted"]==int(i==1) and
                   v["clips"]==0 and v["core"]==1 and
                   abs(v["metres"]*100.-v["direct"])<1.e-8 and
                   all(v[k]==original[k] for k in ("id","revision","jumper","direct")), "original changed")
        pair=reads[3][1]
        demand(len(pair)==2 and all(p["area0"]==.86 and p["count"]==1 and p["id"]!=original["id"]
               and p["clips"]==0 for p in pair), "wrong retained end")
        retained(original, pair)
        demand(pair[0]["metres"]>pair[1]["metres"]+.01 and
               abs(sum(p["metres"] for p in pair)-original["metres"])<1.e-8, "boot length lost")
        for i,n in enumerate((0,1,1,0,1,0),3):
            v,pieces=reads[i]
            demand(pieces==([pair[0]] if i==8 else pair) and v["quoted"]==int(i in (5,7)),
                   "lost end, stale quote or wrong removal")
            demand(posts(v)==(0,0,0,0) and v["wires"]==v["jumper"]==v["direct"]==0 and
                   all(v[k]==pair[n][k] for k in ("id","revision","metres","clips")) and v["core"]==1,
                   "stale connection or wrong selected end")
        return original["metres"], pair[1]["metres"], pair[0]["metres"]
    picks = [0,1,1] + ([1] if case in ("cut","grass") else []) + [1,1,1,0,1,1]
    demand(len(reads)==len(picks), "missing cutter exercise")
    original, pair, three = [p for _,p in reads[:3]]
    demand([len(original),len(pair),len(three)]==[1,2,3], "failed to separate")
    demand(pair[0]==three[0] and len({p["id"] for p in original+pair+three[1:]})==5,
           "section identity changed or recycled")
    for i,((v,pieces),n) in enumerate(zip(reads,picks)):
        if i>=2:
            kept=[three[0],dict(three[2],slot=1)] if i==len(picks)-1 else three
            demand(pieces==kept, "wrong section removed or lost on cancel")
        p=pieces[n]
        demand(p["id"]==v["id"] and p["revision"]==v["revision"] and p["metres"]==v["metres"]
               and v["clips"]==p["clips"] and not v["wires"], "wrong displayed target")
        demand(v["quoted"]==int(len(picks)-i in (6,4,2)), "wrong confirmation state")
        for q in pieces:
            demand(q["count"]==original[0]["count"] and q["area0"]==original[0]["area0"], "stock changed")
        left=sum(q["metres"] for q in pieces)
        demand(abs(left+(three[1]["metres"] if i==len(picks)-1 else 0)-original[0]["metres"])<1e-8,
               "length mismatch")
    if case in ("cut","grass"):
        demand(original[0]["count"]>1 and reads[2][0]["core"]==1 and reads[3][0]["core"]==2,
               "core inspection failed")
    else:
        demand(original[0]["count"]==1,"not a single wire")
    return original[0]["metres"], three[1]["metres"], [p["metres"] for p in reads[-1][1]]
