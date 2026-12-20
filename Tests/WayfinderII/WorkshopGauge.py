"""Stock, thin and thick copper on the same return lead of the starter lamp.
Use Workshop.py's guarded WorkshopReview harness and a fresh private profile
at 24 fps. Print csvExecCmds, then --check LOG after exit. No game launch.
"""
import argparse
import math
from pathlib import Path
import re
import runpy
import sys


def route():
    workshop = Path(__file__).resolve().parents[1] / "Ingenuity" / "Workshop.py"
    events = []
    for event in runpy.run_path(str(workshop))["route"]().split(","):
        events.append(event)
        if event.endswith(" BenchRecord"):
            break
    if not events[-1].endswith(" BenchRecord"):
        raise ValueError("ordinary three-wire entry changed")
    frame = int(events[-1].split(":")[0]) + 10

    def steps(names, gap=8):
        nonlocal frame
        for name in names.split():
            events.append(f"{frame}:Genesis.BookRoute Bench{name}")
            frame += gap

    steps("Back Toggle Pointer")
    frame += 40
    # Ordinary brackets still change slack. Undo that edit before comparing copper.
    steps("CableAim More CheckPlus Undo CheckHome")
    for change in ("", "Thinner", "Thicker"):
        steps("GaugeAim")
        if change:
            steps(change + " GaugeAim")
        steps("GaugeCold Frame Crank")
        frame += 104  # 120 frames from crank to measurement at 24 Hz
        steps("GaugeAim GaugePower Frame Crank")
        frame += 48
        if change:
            steps("Undo CheckHome GaugeAim GaugeCold Frame")
    steps("Exit")
    return ",".join(events)


def require(condition, detail):
    if not condition:
        raise ValueError(detail)


def verify(text):
    require("LogExit: Exiting." in text and not re.search(
        r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text), "unclean exit")
    expected = route()
    marks = list(re.finditer(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text))
    require(",".join(f"{m[2]}:{m[1]}" for m in marks) == expected, "unexpected controls")
    accepted = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text)
    require(accepted == [(cmd, "1") for cmd in re.findall(r"Genesis.BookRoute (Bench\w+)", expected)],
            "a command failed or was skipped")
    require(text.count("BENCH_GAUGE id=") == 8 and text.count("BENCH_LOSS id=") == 3, "sample count")
    sizes = [(.86, 7.8), (.86, 7.8), (.50, 5.6), (.50, 5.6), (.86, 7.8),
             (2.50, 10.4), (2.50, 10.4), (.86, 7.8)]
    samples = []
    watts = {}
    feed_length = None
    for i, mark in enumerate(marks):
        if mark[1].split()[-1] not in ("BenchGaugeCold", "BenchGaugePower"):
            continue
        chunk = text[mark.end():marks[i+1].start()]
        running = mark[1].endswith("Power")
        lines = re.findall(r"BENCH_GAUGE id=(\d+) area=(\S+) jacket=(\S+) cut=(\S+) slack=(\S+) ohms=(\S+) running=(\d)", chunk)
        require(len(lines) == 1, "missing conductor observation")
        key, area, jacket, cut, slack, ohms, on = map(float, lines[0])
        require((area, jacket) == sizes[len(samples)] and on == running, "wrong stock, undo or drive")
        require(key > 0 and math.isfinite(cut) and cut > 0 and math.isfinite(slack) and slack >= 0,
                "invalid wire")
        require(not samples or (key, cut, slack) == samples[0], "different lead, length or slack")
        samples.append((key, cut, slack))
        expected_r = 1.72e-8 * (.01 * cut) / (area * 1.e-6)
        require(math.isclose(ohms, expected_r, rel_tol=1.e-6, abs_tol=1.e-9), "wrong copper resistance")
        flow = re.findall(r"BENCH_LOSS id=(\d+) amps=(\S+) drop=(\S+) loss=(\S+) lamp=(\S+) radps=(\S+) generator=(\S+) feedcm=(\S+)", chunk)
        require(len(flow) == int(running), "missing or spurious live measurement")
        if running:
            lead, amps, drop, loss, lamp, speed, generator, feed = map(float, flow[0])
            require(lead == key and all(map(math.isfinite, (amps, drop, loss, lamp))) and
                    amps > .01 and lamp > .5, "different lead or lamp not powered")
            require(all(map(math.isfinite, (speed, generator, feed))) and feed > 0 and
                    (feed_length is None or feed == feed_length), "invalid drive or changed supply leads")
            feed_length = feed
            # One closed series circuit. Test the actual load at the measured
            # generator speed, even if the loss display alone looks plausible.
            series = .50 + .02 + 12. + .02 * feed * .01 + expected_r
            current = 3. * abs(speed) / series
            require(math.isclose(amps, current, rel_tol=1.e-7) and
                    math.isclose(generator, current, rel_tol=1.e-7) and
                    math.isclose(lamp, 12.*current**2, rel_tol=1.e-7), "inconsistent generator or lamp")
            require(math.isclose(drop, amps*ohms, abs_tol=1.e-8) and
                    math.isclose(loss, amps*amps*ohms, abs_tol=1.e-8), "invalid signed drop or loss")
            watts[area] = loss
    require(len(samples) == 8 and len(watts) == 3 and watts[.50] > watts[.86] > watts[2.50] > 0,
            "expected loss to fall at the matched sampling time")
    return watts


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", type=Path)
    args = parser.parse_args()
    if args.check:
        observed = verify(args.check.read_text(errors="replace"))
        print("PASS same return lead, undo and measured power loss")
        for area in sorted(observed):
            print(f"{area:.2f} mm2   {observed[area]*1000:.3f} mW")
    else:
        events = route()
        last = int(events.split(",")[-1].split(":")[0]) + 60
        print(f"CsvProfile FRAMES={last} -seconds={math.ceil(last/24)+2}", file=sys.stderr)
        print(events)
