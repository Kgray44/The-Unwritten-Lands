"""Unattended solo editor test of the real pause menu, reticle, leads and player contact."""
import re
from pathlib import Path


def route(handle=False):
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
    if handle:
        commands = commands.replace("Confirm Crank Toggle", "Confirm Handle Click Toggle")
    # Check both edits before cranking, preserving the original run time
    # for the meter. A successful key event alone does not prove an edit.
    steps = commands.split()
    drive = steps.index("Handle" if handle else "Crank")
    for i, name in enumerate(steps[:drive]):
        key(550 + 7*i, "Bench" + name)
    for i, name in enumerate(("Toggle", "Delete", "Removed", "Undo", "Restored")):
        key(550 + 7*drive + 6*i, "Bench" + name)
    for i, name in enumerate(steps[drive:], drive):
        key(550 + 8*i, "Bench" + name)
    key(852, "BenchFrame")
    if handle:
        key(854, "BenchMeter")
        key(856, "BenchGrip")
        key(862, "BenchPress")
        key(865, "BenchRelease")
        key(893, "BenchMeter")
        key(897, "BenchFrame")
        key(906, "BenchCrank")
        key(944, "BenchMeter")
        key(948, "BenchFrame")
    delta = 96 if handle else 0
    key(878 + delta, "BenchExit")
    walk = ["900:Input.+key V", "901:Input.-key V", "914:Shot",
                "925:Input.+key D", "941:Shot", "951:Input.-key D", "966:Shot",
                "982:Input.+key A", "998:Shot", "1008:Input.-key A", "1028:Shot", "1100:Shot"]
    for action in walk:
        frame, command = action.split(":",1)
        seq.append(f"{int(frame)+delta}:{command}")
    return ",".join(seq)


def check_meter(text):
    readings = re.findall(r"BENCH_METER turning=([01]) rpm=([-\d.]+) lamps=(\d+) watts=([\d.]+) editable=([01])", text)
    if len(readings)!=3:
        raise ValueError("Missing crank, brake or restart observation")
    for i,(turning,rpm,lamps,watts,editable) in enumerate(readings):
        running = i!=1
        if int(turning)!=running or int(editable)==running or int(lamps)!=1:
            raise ValueError("Wrong drive, edit lock or lamp count")
        if running and (float(rpm)<=0. or float(watts)<=.5):
            raise ValueError("Drive spinning or load not proved")
        if not running and (float(rpm)!=0. or float(watts)!=0.):
            raise ValueError("Brake did not settle")
    return readings


def check(path,handle=False):
    text = Path(path).read_text(errors="replace")
    expected = re.findall(r"Genesis.BookRoute (Bench\w+)",route(handle))
    actual = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)",text)
    if actual != [(command,"1") for command in expected]:
        raise ValueError(f"Workshop control path incomplete: {actual}")
    if handle:
        print("Handle, brake, keyboard restart",check_meter(text))
    if sorted(re.findall(r"WAYFINDER_VALLEY_PLATE index=(\d+)",text)) != list("123456789"):
        raise ValueError("Missing destination views")
    lamp = re.search(r"INGENUITY WINDWARD lamp_W=([\d.]+) parts=(\d+) leads=3 mechanical_input_J=([\d.]+)",text)
    if not lamp or float(lamp[1]) <= .5 or float(lamp[3]) <= 0:
        raise ValueError("Lamp did not receive power")
    lines = re.findall(r"INGENUITY WINDWARD line=(\d+) peak_cm=([\d.]+) recovery_cm=([\d.]+) player=(\d+) peers=\d+ returned=(\d+)",text)
    if not any(int(body) & int(back) & (1<<int(i)) and float(peak)>4 and float(delta)>2
               for i,peak,delta,body,back in lines):
        raise ValueError("No verified player contact followed by cable recovery")
    print(f"PASS gallery, field controls, three leads, {lamp[1]} W lamp, cable recovery {lines}")


if __name__ == "__main__":
    import argparse
    parser=argparse.ArgumentParser()
    parser.add_argument("--handle",action="store_true")
    parser.add_argument("log",nargs="?")
    args=parser.parse_args()
    if args.log:
        check(args.log,args.handle)
    else:
        print(route(args.handle))
