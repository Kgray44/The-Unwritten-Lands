"""Private WorkshopSeat extension. Use the same guarded WorkshopReview launch
at 24 Hz, fresh profile per run. Generate normal, brake and reverse separately.
After exit, --check LOG verifies one run. --compare NORMAL BRAKE REVERSE
also checks independent shaft response under a load and reversed polarity.
"""
import argparse
import math
from pathlib import Path
import re
import sys

import WorkshopSeat


def route(mode):
    events = []
    for event in WorkshopSeat.route().split(","):
        if event.endswith(" BenchTrayShaft"):
            break
        events.append(event)
    if not events[-1].endswith(" BenchFrame"):
        raise ValueError("unexpected WorkshopSeat entry")
    frame = int(events[-1].split(":")[0]) + 10

    def step(name, gap=8):
        nonlocal frame
        events.append(f"{frame}:Genesis.BookRoute Bench{name}")
        frame += gap

    def steps(names):
        for name in names.split():
            step(name)

    def stock(name, advance=0):
        steps(f"Tray{name} Pointer RotorAxis")
        if advance:
            # Keep the first depth increment clear of any seat adjustment.
            step("DepthClear")
            # Spin -> Size -> Module -> Grid -> Angles -> Surface -> Magnet
            # -> Target -> Depth. Each command goes through actual Slate.
            for _ in range(8):
                step("AxisTab", 3)
            for _ in range(advance):
                step("Increment", 3)
            step("RotorAxis")
        if name == "Motor":
            step("Frame")
        step("Pointer")

    steps("Starter TraySwitch Pointer RelaySwitch Pointer")
    stock("Bearing")
    stock("Shaft")
    if mode == "brake":
        stock("Brake", 27)
    else:
        frame += 6*8 + (8+27)*3  # match the brake run's elapsed frames
    stock("Flywheel", 17)
    steps("TrayMotor Frame Pointer Back")
    stock("Motor")
    steps("Wire G0 Pointer S0 Pointer Confirm")
    a, b = ("M1", "M0") if mode == "reverse" else ("M0", "M1")
    steps(f"S1 Pointer {a} Pointer Confirm {b} Pointer G1 Pointer Frame Confirm")
    steps("Crank MotorAim")
    frame += 96
    steps("MotorMeter Frame Toggle Pointer MotorAim")
    frame += 40
    steps("MotorMeter Frame")
    frame += 560
    steps("MotorMeter Frame Toggle Pointer")
    step("MotorAim", 4)
    steps("MotorMeter Frame")
    frame += 16
    steps("MotorMeter Frame Exit")
    return ",".join(events)


def check(mode, path):
    log = path.read_text(errors="replace")
    expected = route(mode)
    events = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', log)
    if ",".join(f"{f}:{cmd}" for cmd, f in events) != expected:
        raise ValueError("wrong route or missed event")
    accepted = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", log)
    if accepted != [(k, "1") for k in re.findall(r"Genesis.BookRoute (Bench\w+)", expected)]:
        raise ValueError("a Workshop command failed or was skipped")
    if "LogExit: Exiting." not in log or re.search(r"Fatal error|Ensure condition failed|: Error:", log):
        raise ValueError("unclean shutdown")
    rows = [dict(item.split("=", 1) for item in line.split())
            for line in re.findall(r"BENCH_MOTOR ([^\r\n]+)", log)]
    if len(rows) != 5 or len({r["id"] for r in rows}) != 1 or not int(rows[0]["id"]):
        raise ValueError("need five readings on the same motor")
    for r, closed in zip(rows, [0, 1, 1, 0, 0], strict=True):
        if (int(r["closed"]), int(r["brake"]), int(r["reverse"])) != (closed, mode == "brake", mode == "reverse"):
            raise ValueError("unexpected wiring, load or switch state")
        for k in ("rpm", "crank", "rad", "volts", "amps", "torque"):
            r[k] = float(r[k])
            if not math.isfinite(r[k]):
                raise ValueError(k)
        if not math.isclose(r["rpm"], r["rad"]*60/math.tau, abs_tol=.00001):
            raise ValueError("inconsistent shaft units")
        if not closed and (abs(r["amps"]) > .0001 or abs(r["torque"]) > .0001):
            raise ValueError("open switch still producing torque")
    first, early, steady, coast, later = rows
    if abs(first["rpm"]) > .001 or not all(abs(r["crank"]) > .01 for r in rows):
        raise ValueError("motor already moving before contact or no drive")
    if abs(steady["rpm"]) <= .01 or steady["volts"]*steady["amps"] <= 0 or steady["torque"]*steady["rad"] <= 0:
        raise ValueError("no measured powered rotation")
    if (not abs(later["rpm"]) < abs(coast["rpm"]) < abs(steady["rpm"])
            or early["rpm"]*steady["rpm"] <= 0 or coast["rpm"]*steady["rpm"] <= 0
            or later["rpm"]*steady["rpm"] < 0):
        raise ValueError("check rotation and opening response")
    return steady


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    modes = ("normal", "brake", "reverse")
    parser.add_argument("mode", nargs="?", choices=modes, default="normal")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--check", type=Path)
    group.add_argument("--compare", type=Path, nargs=3)
    args = parser.parse_args()
    if args.compare:
        normal, brake, reverse = [check(m, p) for m, p in zip(modes, args.compare, strict=True)]
        if any(normal[k]*reverse[k] >= 0 for k in ("rpm", "torque", "amps", "volts")):
            raise ValueError("motor failed to reverse")
        if not (abs(brake["rpm"]) < abs(normal["rpm"]) and abs(brake["amps"]) > abs(normal["amps"])
                and abs(brake["crank"]) < abs(normal["crank"])):
            raise ValueError("load response not established")
        print("PASS motor load and polarity", normal, brake, reverse)
    elif args.check:
        print("PASS", args.mode, check(args.mode, args.check))
    else:
        commands = route(args.mode)
        frames = int(commands.split(",")[-1].split(":")[0]) + 48
        print(f"CsvProfile FRAMES={frames} -seconds={math.ceil(frames/24)+2}", file=sys.stderr)
        print(commands)
