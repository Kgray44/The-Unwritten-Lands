"""One real starter, charge switch, empty battery, load switch and lamp.
Print csvExecCmds for the guarded WorkshopReview harness at fixed 24 Hz.
Use a fresh solo profile, then --check LOG after exit. No launch here.
"""
import argparse
import math
from pathlib import Path
import re
import runpy
import sys


def route(pad=False, tray=False):
    harness = Path(__file__).resolve().parents[1] / "Ingenuity" / "Workshop.py"
    events = []
    for event in runpy.run_path(str(harness))["route"]().split(","):
        events.append(event)
        if event.endswith(" BenchStarter"):
            break
    if not events[-1].endswith(" BenchStarter"):
        raise ValueError("unexpected Workshop entry")
    frame = int(events[-1].split(":")[0]) + 12

    def steps(names, gap=8):
        nonlocal frame
        for name in names.split():
            events.append(f"{frame}:Genesis.BookRoute Bench{name}")
            frame += gap

    for part, site in (("Switch", "A"), ("Battery", "B"), ("Switch", "D"), ("Lamp", "L")):
        steps(f"Tray{part} Pointer BankSite{site} Pointer")
    steps("Wire")
    for start, end in (("G0", "A0"), ("A1", "B0"), ("B1", "G1"),
                       ("B0", "D0"), ("D1", "L0"), ("L1", "B1")):
        steps(f"Bank{start} Click Bank{end} Click Confirm")
    steps("Back BankAim BankRead Frame BankCharge Pointer")
    frame += 24
    start = frame
    steps("Crank BankAim")
    frame = start + 8 * 24
    steps("BankRead Frame")
    if tray:
        steps("BankCharge Frame")
    frame = start + 16 * 24 - 8
    steps("BankCharge Pointer")
    frame += 24
    steps("Crank")
    frame += 56
    steps("BankAim BankRead Delete BankDenied Frame")
    steps("BankLoad Pointer")
    frame += 56
    steps("BankAim BankRead Frame BankLoad")
    if tray:
        # Aim away from the pack without extending the discharge interval.
        events.append(f"{frame-4}:Genesis.BookRoute BenchFrame")
    steps("Pointer")
    frame += 24
    # Open both switches before touching history. Undo cannot hide a
    # refund behind a few frames of lamp consumption or generator output.
    steps("BankAim BankRead Frame BankReturn Delete BankAim BankRead Frame")
    steps("Undo BankAim BankRead")
    steps("PadConflict BankAim BankRead PadRedo" if pad else "Redo")
    steps("BankAim BankRead Undo BankAim BankRead Frame Exit")
    return ",".join(events)


def require(test, message):
    if not test:
        raise ValueError(message)


def verify(text, pad=False, tray=False):
    require("LogExit: Exiting." in text and not re.search(
        r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text), "unclean exit")
    marks = list(re.finditer(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text))
    expected = route(pad, tray)
    require(",".join(f"{m[2]}:{m[1]}" for m in marks) == expected, "unexpected controls")
    accepted = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text)
    require(accepted == [(cmd, "1") for cmd in re.findall(r"Genesis.BookRoute (Bench\w+)", expected)],
            "command refused or skipped")
    stages = [(6, 0, 0, 0), (6, 1, 0, 1), (6, 0, 0, 0), (6, 0, 0, 0), (6, 0, 1, 0),
              (6, 0, 0, 0), (5, 0, 0, 0), (6, 0, 0, 0), (5, 0, 0, 0), (6, 0, 0, 0)]
    if pad:
        stages.insert(8, (6, 0, 0, 0))
    require(text.count("BENCH_BANK id=") == len(stages), "wrong sample count")
    stored, percent = [], []
    owner = None
    for i, mark in enumerate(marks):
        if mark[1].split()[-1] not in ("BenchBankRead", "BenchBankDenied"):
            continue
        chunk = text[mark.end():marks[i+1].start()]
        lines = re.findall(r"BENCH_BANK id=(\d+) wires=(\d+) charge=(\d) load=(\d) turning=(\d) "
                           r"joules=(\S+) pct=(\S+) amps=(\S+) volts=(\S+) lamp=(\S+)", chunk)
        require(len(lines) == 1, "missing or duplicate sample")
        key, count, charge, load, turn, energy, pct, amps, volts, lamp = map(float, lines[0])
        n = len(stored)
        require((count, charge, load, turn) == stages[n], f"wrong circuit at observation {n}")
        require(key > 0 and (owner is None or key == owner), "battery identity changed")
        owner = key
        require(all(math.isfinite(v) for v in (energy, pct, amps, volts, lamp)) and
                energy >= 0 and 0 <= pct <= 100 and lamp >= 0, "invalid measurement")
        # Bench stock is a 12 V, 0.25 Ah pack. Match the actual identity's
        # stored energy to the reported percentage, including idle snapshots.
        require(math.isclose(pct, 100.*energy/(12.*.25*3600.), abs_tol=1.e-8), "bad charge scale")
        if load:
            require(amps < 0 < volts and .5 < lamp <= -volts*amps + 1.e-6, "no independent lamp load")
        elif charge:
            require(amps > 0 and volts > 0 and lamp < 1.e-6, "no charge current")
        else:
            require(abs(amps) < 1.e-6 and lamp < 1.e-6, "open circuit draws power")
        stored.append(energy)
        percent.append(pct)
    for seq in (stored, percent):
        require(len(seq) == len(stages) and 0 == seq[0] < seq[1] <= seq[2], "wrong initial charge")
        require(seq[2] == seq[3], "a refused removal changed the battery")
        require(seq[3] > seq[4] >= seq[5] >= 0, "lamp did not consume charge")
        require(all(v == seq[5] for v in seq[6:]), "history restored or lost spent charge")
    return stored


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", type=Path)
    parser.add_argument("--pad", action="store_true", help="Include Inspect controller Redo and a modifier conflict")
    parser.add_argument("--tray", action="store_true", help="Photograph the status away from the battery")
    args = parser.parse_args()
    if args.check:
        print("PASS stored joules across charge, denial, wiring, lamp and history",
              verify(args.check.read_text(errors="replace"), args.pad, args.tray))
    else:
        events = route(args.pad, args.tray)
        last = int(events.split(",")[-1].split(":")[0]) + 60
        print(f"CsvProfile FRAMES={last} -seconds={math.ceil(last/24)+2}", file=sys.stderr)
        print(events)
