"""Ordinary Workshop stock, front-on shaft, moving view, and restoration."""
import math
from pathlib import Path
import re
import runpy
import sys


def route():
    ordinary = runpy.run_path(str(Path(__file__).resolve().parents[1] / "Ingenuity" / "Workshop.py"))
    commands = []
    for event in ordinary["route"]().split(","):
        if event.endswith(" BenchStarter"):
            break
        commands.append(event)
    assert commands[-1].endswith(" BenchFrame")
    actions = """
        TrayShaft Pointer Axle Frame Pointer Frame
        TrayFlywheel Pointer Seat Frame Pointer Frame
        TrayCrank Down ToAxle Frame Up Frame CheckSeat
        Axle Zoom Frame CheckSeat Orbit Frame CheckSeat Home Frame CheckSeat
        Undo Redo CheckSeat Exit
    """.split()
    start = int(commands[-1].split(":")[0]) + 10
    commands.extend(f"{start+i*10}:Genesis.BookRoute Bench{name}" for i, name in enumerate(actions))
    return ",".join(commands)


def verify(log):
    expected = re.findall(r"Genesis.BookRoute (Bench\w+)", route())
    actual = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", log)
    if actual != [(cmd, "1") for cmd in expected]:
        raise ValueError(f"Missing actions or refusals: {[cmd for cmd, ok in actual if ok != '1']}")
    samples = re.findall(r"BENCH_MOUNT connected=1 wheel=([-\d.]+) crank=([-\d.]+) eye=([-\d.]+),([-\d.]+),([-\d.]+)", log)
    if len(samples) != 5 or len({s[:2] for s in samples}) != 1:
        raise ValueError("Expected a connected, unchanged shaft, flywheel and hand crank")
    start, zoom, orbit, home, restored = [tuple(map(float, s[2:])) for s in samples]
    if zoom[0] <= start[0]+30 or abs(orbit[1]-zoom[1]) < 30 or abs(orbit[2]-zoom[2]) < 5:
        raise ValueError("Lens did not dolly and pivot")
    if max(math.dist(start, home), math.dist(start, restored)) > .1:
        raise ValueError("Home did not restore the original view")
    if "LogExit: Exiting" not in log or re.search(r"Ensure condition failed|Fatal error|: Error:", log):
        raise ValueError("Unclean session")


if __name__ == "__main__":
    if len(sys.argv) == 1:
        print(route())
    else:
        verify(Path(sys.argv[1]).read_text(errors="replace"))
        print("PASS click flywheel, drag hand crank, dolly, orbit, reset and restore")
