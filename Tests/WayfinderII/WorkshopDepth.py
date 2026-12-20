"""WorkshopReview, 24 fps, separate fresh BookRoute-* profile per case.
Print csvExecCmds and budgets, or validate an exited process with --check LOG.
stack exercises the same assembly in two views. outside uses real E presses
after the ordinary starter and wired lamp. Requires the guarded review includes.
"""
import argparse
import math
from pathlib import Path
import re
import sys
import WorkshopSeat


def route(case):
    commands = []
    for event in WorkshopSeat.route().split(","):
        if event.endswith(" BenchTrayShaft"):
            break
        commands.append(event)
    if not commands[-1].endswith(" BenchFrame"):
        raise ValueError("unexpected Workshop entry")
    frame = int(commands[-1].split(":")[0]) + 10

    def emit(cmd, wait=9):
        nonlocal frame
        commands.append(f"{frame}:{cmd}")
        frame += wait

    def steps(names, wait=9):
        for name in names.split():
            emit("Genesis.BookRoute Bench" + name, wait)

    if case == "outside":
        steps("Starter TraySwitch Pointer PlaceSwitch Pointer TrayLamp Pointer PlaceLamp Pointer")
        steps("Wire G0 Pointer S0 Pointer Confirm S1 Pointer L0 Pointer Confirm L1 Pointer G1 Pointer Confirm Record Frame Exit")
        frame += 32
        steps("WalkKeyViewDown", 2)
        steps("WalkKeyViewUp", 32)
        steps("WalkKeyRightDown", 8)
        steps("WalkKeyRightUp", 36)
        for aim in ("TowardSwitch", "TowardGrip"):
            steps(" ".join([aim]*4))
            emit("Shot ShowUI", 12)
            steps("WalkKeyUseDown", 2)
            steps("WalkKeyUseUp", 30)
            emit("Shot ShowUI", 12)
        steps("Open Enter", 14)
        steps("Meter Frame Exit", 10)
    else:
        if case == "oblique":
            steps("Axle Orbit Frame", 20)
        steps("TrayShaft Pointer DepthAxis Pointer StockGear Pointer DepthAxis Pointer Frame")
        steps("StockSprocket Down DragAxis DepthRead Frame AltFront DepthRead FineFront DepthRead Frame")
        steps("AltRear AltRear AltRear BlockedDepth Frame AltFront AltFront AltFront Up StackRead")
        # Same free stock, different controls. PgUp approaches the player.
        steps("StockPulley Pointer DepthFree DepthRead FrontStep DepthRead RearStep DepthRead Pointer StackRead")
        steps("StockGear Pointer DepthOther Pointer Frame StackRead Undo StackRead Redo StackRead Home Frame StackRead")
        steps("Exit")
    return ",".join(commands)


def verify(case, text):
    if "LogExit: Exiting." not in text or re.search(r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text):
        raise ValueError("unclean exit or rejected menu key")
    events = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text)
    expected = route(case)
    if ",".join(f"{f}:{cmd}" for cmd, f in events) != expected:
        raise ValueError("unexpected events")
    ok = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text)
    if ok != [(name, "1") for name in re.findall(r"Genesis.BookRoute (Bench\w+)", expected)]:
        raise ValueError([event for event in ok if event[1] != "1"])
    if case == "outside":
        uses = re.findall(r'BENCH_USE verb="([^"]*)" allowed=(\d+) accepted=(\d+)', text)
        if uses != [("Close switch", "1", "1"), ("Turn crank", "1", "1")]:
            raise ValueError(("outside E", uses))
        watts = re.findall(r"BENCH_METER turning=1 rpm=[-\d.]+ lamps=1 watts=([\d.]+) editable=\d lit=1", text)
        if len(watts) != 1 or not float(watts[0]) > .5:
            raise ValueError("powered lamp not confirmed after return")
        return
    depths = re.findall(r"BENCH_DEPTH raw=([-\d.]+) ghost=(\d) x=([-\d.]+) shown=(\d) drag=(\d) count=(\d+)", text)
    if not re.search(r"BENCH_BLOCK raw=-7\.100 shown=0 token=0 reason=\S", text):
        raise ValueError("missing blocked state")
    if len(depths) != 6:
        raise ValueError("missing previews")
    for i, ((raw, ghost, x, shown, drag, n), target) in enumerate(zip(depths, [-9, -10, -10.1, 0, -1, 0])):
        if (ghost, shown, int(drag), int(n)) != ("1", "1", int(i<3), 2 if i<3 else 3) or abs(float(x)-target) > .015:
            raise ValueError(("depth", i, target, depths[i]))
    checks = re.findall(r"BENCH_STACK count=(\d+) gear=([-\d.]+) sprocket=([-\d.]+) eye=([-\d.]+),([-\d.]+),([-\d.]+)", text)
    if [int(row[0]) for row in checks] != [3, 4, 5, 4, 5, 5]:
        raise ValueError("installation or history")
    eyes = [tuple(map(float, row[3:])) for row in checks]
    if any(abs(float(g)) > .015 or abs(float(s)+10.1) > .015 for _, g, s, *_ in checks):
        raise ValueError("preview differs from installation")
    if any(math.dist(eyes[0], eye) > .1 for eye in eyes[:-1]) or abs(eyes[-1][1]) > .1:
        raise ValueError("wheel moved the view or Home failed")
    if (abs(eyes[0][1]) > 30) != (case == "oblique"):
        raise ValueError("incorrect perspective")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("case", choices=("front", "oblique", "outside"))
    p.add_argument("--check", type=Path)
    a = p.parse_args()
    if a.check:
        verify(a.case, a.check.read_text(errors="replace"))
        print("PASS", a.case)
    else:
        events = route(a.case)
        last = int(events.split(",")[-1].split(":")[0]) + 60
        print(f"CsvProfile FRAMES={last} -seconds={math.ceil(last/24)+2}", file=sys.stderr)
        print(events)
