"""Unattended solo editor test of the real pause menu, reticle, leads and player contact."""
import re
from pathlib import Path


def route(handle=False,branches=False,direct=False):
    seq = []

    def key(frame, name):
        seq.append(f"{frame}:Genesis.BookRoute {name}")

    # Fresh profile, starting on the normal front door. Continue is disabled.
    key(250, "Enter")
    key(395, "BenchOpen")
    key(408, "Frame")
    key(418, "Down")
    key(424, "Down")
    key(432, "Enter")
    key(481, "Frame")
    key(492, "Enter")  # Cancel stays selected, no visit or save
    key(506, "Frame")
    key(518, "BenchEnter")
    commands = """Frame Starter Frame TraySwitch Click PlaceSwitch Frame Click
        TrayLamp Click PlaceLamp Frame Click Wire G0 Click S0 Click Frame Confirm
        S1 Click L0 Click Confirm L1 Click G1 Click Frame Confirm Crank Toggle Click"""
    if branches:
        # Same three-lamp circuit as TestWindward. Aim at real, fitted posts.
        commands = commands.replace("Wire G0", "TrayLamp Click PlaceLow Click TrayLamp Click PlaceHigh Click Wire G0")
        commands = commands.replace("Confirm Crank", "Confirm Low0 Click S1 Click Confirm G1 Click Low1 Click Confirm "
                                    "Loft0 Click S1 Click Confirm G1 Click Loft1 Click Frame Confirm Crank")
        commands = commands.replace("Click","Pointer")
    if direct:
        if branches or not handle:
            raise ValueError("Use --direct with --handle on a single lamp")
        commands = commands.replace("TrayLamp Click PlaceLamp Frame Click Wire G0 Click S0 Click Frame Confirm",
                                    "TrayLamp Down ToLamp Frame Up G0 Down ToSwitch Frame Up Wire")
    if handle:
        commands = commands.replace("Confirm Crank Toggle", "Confirm Handle Click Toggle")
    # Check both edits before cranking, preserving the original run time
    # for the meter. A successful key event alone does not prove an edit.
    steps = commands.split()
    drive = steps.index("Handle" if handle else "Crank")
    for i, name in enumerate(steps[:drive]):
        key(550 + 7*i, "Bench" + name)
    for i, name in enumerate(("Record", "Toggle", "Delete", "Removed", "Frame", "Undo", "Restored", "Frame")):
        key(550 + 7*drive + 4*i, "Bench" + name)
    delay=8*(drive-31)+8
    if direct:
        edits = '''LampAim Down Slide Frame Back Up CheckHome
            LampAim Down Slide SlideMore Frame Up CheckMove Frame Undo CheckHome
            CableAim Frame More CheckPlus CableAim Less CheckHome
            CableAim Delete CheckCut Undo CheckHome Redo CheckCut Undo CheckHome
            Refit Frame Back Restored'''.split()
        for i,name in enumerate(edits):
            key(550+7*drive+36+8*i,"Bench"+name)
        delay+=8*len(edits)+12
    if branches:
        for i,name in enumerate(("Side", "Frame", "Front")):
            key(550 + 7*drive + 35 + 12*i, "Bench"+name)
        # Open refit between leads and recheck the same wiring on return.
        for i,name in enumerate(("Wire","Refit","Frame","Back","Restored")):
            key(550 + 7*drive + 72 + 14*i, "Bench"+name)
        delay+=120
    for i, name in enumerate(steps[drive:]):
        key(798 + delay + 8*i, "Bench" + name)
    if branches:
        # Three parallel 12 ohm lamps trip the stock 6 A protection.
        # Brake, remove just the top lamp, then restart with the switch closed.
        for offset,name in ((52,"Frame"),(64,"Crank"),(104,"Loft0"),
                            (114,"Delete"),(122,"Frame"),(135,"Crank")):
            key(798+delay+offset,"Bench"+name)
        delay+=135
    def late(frame, name):
        key(frame+delay,name)
    late(852, "BenchFrame")
    if handle:
        for frame, name in ((854,"Meter"),(856,"Grip"),(862,"Press"),(865,"Release"),
                            (893,"Meter"),(897,"Frame"),(906,"Crank"),(944,"Meter"),(948,"Frame")):
            late(frame,"Bench"+name)
    if direct:
        late(953,"BenchCableAim")
        late(960,"BenchPowerFlow")
        late(963,"BenchFrame")
    delta = delay+(96 if handle else 0)
    key(878 + delta, "BenchExit")
    walk = ["900:Input.+key V", "901:Input.-key V", "914:Shot",
                "925:Input.+key D", "941:Shot", "951:Input.-key D", "966:Shot",
                "982:Input.+key A", "998:Shot", "1008:Input.-key A", "1028:Shot", "1100:Shot"]
    for action in walk:
        frame, command = action.split(":",1)
        seq.append(f"{int(frame)+delta}:{command}")
    frames=[int(event.split(":",1)[0]) for event in seq]
    assert frames==sorted(set(frames))
    return ",".join(seq)


def fan():
    """Unpowered 24-way terminal stress case, with no starter drive."""
    seq=route().split("550:Genesis.BookRoute")[0].rstrip(",").split(",")
    actions=[]
    for i in range(25):
        actions.extend(("TrayLamp" if i else "TraySwitch","Pointer","FanPlace","Pointer"))
    actions.extend(("Frame","Wire"))
    for i in range(24):
        a,b=("FanLamp","S0") if i%2 else ("S0","FanLamp")
        actions.extend((a,"Pointer",b,"Pointer","Confirm"))
    actions.extend(("Record","Frame","Side","Frame","Front","Toggle","Delete","Removed","Frame",
                    "Undo","Restored","Frame","Exit"))
    for i,action in enumerate(actions):
        seq.append(f"{550+6*i}:Genesis.BookRoute Bench{action}")
    return ",".join(seq)


def check_fan(path):
    text=Path(path).read_text(errors="replace")
    actual=re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)",text)
    expected=re.findall(r"Genesis.BookRoute (Bench\w+)",fan())
    if actual!=[(command,"1") for command in expected]:
        raise ValueError(f"Incomplete fan route {len(actual)}/{len(expected)}. Refusals "
                         f"{[(i,v) for i,v in enumerate(actual) if v[1]!='1'][:8]}")
    if (text.count("BENCH_WIRING lamps=24 branches=24 wires=24")!=1 or "LogExit: Exiting" not in text
            or re.search(r"Ensure condition failed|Fatal error|: Error:",text)):
        raise ValueError("Invalid fan state")
    print("PASS 24 connections on one terminal, remove and restore all 24 by ID")


def check_meter(text, bulbs=1):
    readings = re.findall(r"BENCH_METER turning=([01]) rpm=([-\d.]+) lamps=(\d+) watts=([\d.]+) editable=([01]) lit=(\d+)", text)
    if len(readings)!=3:
        raise ValueError("Missing crank, brake or restart observation")
    for i,(turning,rpm,lamps,watts,editable,lit) in enumerate(readings):
        running = i!=1
        if int(lit)!=(bulbs if running else 0) or int(turning)!=running or int(editable)==running or int(lamps)!=bulbs:
            raise ValueError("Wrong drive, edit lock or lamp count")
        if running and (float(rpm)<=0. or float(watts)<=.5):
            raise ValueError("Drive spinning or load not proved")
        if not running and (float(rpm)!=0. or float(watts)!=0.):
            raise ValueError("Brake did not settle")
    return readings


def check(path,handle=False,branches=False,direct=False):
    text = Path(path).read_text(errors="replace")
    expected = re.findall(r"Genesis.BookRoute (Bench\w+)",route(handle,branches,direct))
    actual = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)",text)
    if actual != [(command,"1") for command in expected]:
        raise ValueError(f"Workshop controls {len(actual)}/{len(expected)}. Refusals "
                         f"{[(i,v) for i,v in enumerate(actual) if v[1]!='1'][:8]}")
    bulbs=3 if branches else 1
    leads=2*bulbs+1
    if text.count(f"BENCH_WIRING lamps={bulbs} branches={bulbs} wires={leads}")!=1:
        raise ValueError("Missing installed branch topology")
    if "LogExit: Exiting" not in text or re.search(r"Ensure condition failed|Fatal error|: Error:",text):
        raise ValueError("Unclean session")
    if direct:
        edits=re.findall(r"BENCH_EDIT check=BenchCheck(\w+) wires=(\d+) item=(\d+) offset=([\d.]+)",text)
        if [a for a,*_ in edits]!="Home Move Home Plus Home Cut Home Cut Home".split() or len({e[2] for e in edits})!=1:
            raise ValueError(f"Wrong edit history {edits}")
        for kind,count,wire,motion in edits:
            if int(count)!=(2 if kind=="Cut" else 3) or (float(motion)>3.)!=(kind=="Move"):
                raise ValueError(f"Unexpected displacement or wire loss {edits}")
        flow=re.findall(r"BENCH_POWER id=(\d+) amps=([-\d.]+) drop=([-\d.]+) loss=([\d.]+) ohms=([\d.]+)",text)
        if len(flow)!=1 or flow[0][0]!=edits[0][2]:
            raise ValueError("Missing current on installed wire")
        amps,drop,loss,ohms=map(float,flow[0][1:])
        if min(loss,ohms)<=0 or abs(drop-amps*ohms)>1e-6 or abs(drop*amps-loss)>1e-6:
            raise ValueError(f"Wrong conductor readback {flow}")
        print("PASS drag, cancellation, move cm",edits[1][3],"cut, redo, slack and powered lead",flow)
    if (branches or direct) and text.count("REEL_OPEN device=")!=1:
        raise ValueError("Refit did not open on the wired board")
    if branches:
        bulbs,leads=2,5
    if handle:
        print("Handle, brake, keyboard restart",check_meter(text,bulbs))
    if sorted(re.findall(r"WAYFINDER_VALLEY_PLATE index=(\d+)",text)) != list("123456789"):
        raise ValueError("Missing destination views")
    lamp = re.search(rf"INGENUITY WINDWARD lamp_W=([\d.]+) parts=(\d+) leads={leads} mechanical_input_J=([\d.]+)",text)
    if not lamp or float(lamp[1]) <= .5 or float(lamp[3]) <= 0:
        raise ValueError("Lamp did not receive power")
    lines = re.findall(r"INGENUITY WINDWARD line=(\d+) peak_cm=([\d.]+) recovery_cm=([\d.]+) player=(\d+) peers=\d+ returned=(\d+)",text)
    if not any(int(body) & int(back) & (1<<int(i)) and float(peak)>4 and float(delta)>2
               for i,peak,delta,body,back in lines):
        raise ValueError("No verified player contact followed by cable recovery")
    print(f"PASS gallery, field controls, {leads} leads, {lamp[1]} W lamp, cable recovery {lines}")


if __name__ == "__main__":
    import argparse
    parser=argparse.ArgumentParser()
    parser.add_argument("--direct",action="store_true")
    parser.add_argument("--fan",action="store_true")
    parser.add_argument("--branches",action="store_true")
    parser.add_argument("--handle",action="store_true")
    parser.add_argument("log",nargs="?")
    args=parser.parse_args()
    if args.direct and (args.fan or args.branches or not args.handle):
        parser.error("Use --direct with --handle only")
    if args.fan:
        if args.branches or args.handle:
            parser.error("The fan uses an unpowered board")
        if args.log:
            check_fan(args.log)
        else:
            print(fan())
    elif args.log:
        check(args.log,args.handle,args.branches,args.direct)
    else:
        print(route(args.handle,args.branches,args.direct))
