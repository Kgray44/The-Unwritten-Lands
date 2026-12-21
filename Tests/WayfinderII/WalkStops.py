"""Solo 24 Hz, --WorkshopReview. Walk to two empty roller seats after leaving the board."""
import argparse
from pathlib import Path
import re
import WorkshopWinch


def route(resume=False):
    if resume:
        raise ValueError("Fresh session only")
    events = []
    for command in WorkshopWinch.route(dual=True).split(","):
        if command.endswith(" BenchHoistTrayLimit"):
            break
        events.append(command)
    if not events[-1].endswith(" BenchPointer"):
        raise ValueError("Winch fixture changed")
    now = int(events[-1].split(":")[0]) + 12

    def step(name, wait=10):
        nonlocal now
        events.append(f"{now}:Genesis.BookRoute Bench{name}")
        now += wait

    def press(key, frames, rest=20):
        step("WalkKey" + key + "Down", frames)
        step("WalkKey" + key + "Up", rest)

    def aim(name):
        for _ in range(4):
            step("Reach" + name, 8)

    for name in "TraySwitch Pointer HoistWalkFeed Pointer Frame".split():
        step(name)
    step("Exit", 40)
    press("View", 2, 36)
    aim("Front")
    press("Right", 16, 36)
    press("Forward", 3, 36)
    for name in ("Upper", "Bed", "Feed"):
        aim(name)
        step("Frame", 15)
        press("Use", 2)
        step("ReachHeld" if name == "Feed" else "ReachIdle")
    press("Cancel", 2)
    step("ReachIdle")
    aim("Feed")
    press("Use", 2)
    step("ReachHeld")
    aim("End")
    step("Frame", 15)
    press("Use", 2)
    step("ReachIdle")
    step("Frame", 20)
    step("Open", 32)
    step("Enter", 48)
    step("HoistWalkRead")
    step("Frame")
    step("Exit")
    return ",".join(events)


def verify(text, resume=False):
    check = WorkshopWinch.require
    check("LogExit: Exiting." in text and not re.search(
        r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text), "unclean session")
    expected = route(resume)
    marks = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text)
    check(",".join(f"{frame}:{cmd}" for cmd, frame in marks) == expected, "input order")
    check(re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text) ==
          [(cmd, "1") for cmd in re.findall(r"Genesis.BookRoute (Bench\w+)", expected)], "rejected input")
    use = re.findall(r'BENCH_USE verb="([^"]+)" allowed=(\d+) accepted=(\d+)', text)
    check(use == [(verb, "1", "1") for verb in
          ("Fit upper limit", "Fit lower limit", "Start wire", "Start wire", "Attach wire")], "field actions")
    before = re.findall(r"BENCH_STORE pack=(\d+) closed=0 crank=0 joules=([\d.]+)", text)
    after = re.findall(r"BENCH_WALK_FIT pack=(\d+) upper=(\d+) bed=(\d+) feed=(\d+) lead=(\d+) joules=([\d.]+)", text)
    check(len(before) == 2 and len(after) == 1 and float(before[0][1]) == 0 and
          before[0][0] == before[1][0] == after[0][0] and float(before[1][1]) == float(after[0][-1]) > 0 and
          len(set(after[0][:5])) == 5 and min(map(int, after[0][:5])) > 0, "identity or stored energy")
    return after[0]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", type=Path)
    args = parser.parse_args()
    print(verify(args.check.read_text(errors="replace")) if args.check else route())
