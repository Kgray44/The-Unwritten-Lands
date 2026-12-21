"""Read a closed -ExplorerSpoolProbe editor log. No launch, input or profile changes.

Use separate single and multicore drafts. In each run unroll, hold still, take
up, and switch V both ways while connected. Finish one run and cancel another.
Record both views for separate visual inspection. Numeric samples do not prove
visibility, focus cancellation, stock conservation or uninterrupted playback.
"""
import math
import re
import sys
from pathlib import Path


def check(lines, expected_runs=2):
    active = {}
    done = []
    for row, line in enumerate(lines, 1):
        if "SPOOL_HAND f=" not in line and "SPOOL_STOW f=" not in line:
            continue
        fields = dict(re.findall(r"(\w+)=([^\s]+)", line))
        run = int(fields["run"])
        if "SPOOL_STOW f=" in line:
            if run not in active:
                raise ValueError(f"line {row} unmatched stow")
            done.append(active.pop(run))
            continue
        if active and run not in active:
            raise ValueError(f"line {row} simultaneous spools")
        seq = active.setdefault(run, [])
        frame = int(fields["f"])
        paid, turns, radius, draw, palm, gap = (
            float(fields[k]) for k in ("paid_cm", "turns", "layer_r", "draw", "palm_cm", "gap_cm"))
        if not all(map(math.isfinite, (paid, turns, radius, draw, palm, gap))):
            raise ValueError(f"line {row} invalid pose")
        if not (0 <= paid <= 2400 and radius > 0 and turns >= 0 and 0 < draw <= 1):
            raise ValueError(f"line {row} invalid winding")
        if draw >= .999 and not 0 <= palm <= 2.5:
            raise ValueError(f"line {row} missed handle")
        if int(fields["anchored"]) == 1:
            if not 0 <= gap <= .1:
                raise ValueError(f"line {row} missing lead or open join")
        elif gap != -1:
            raise ValueError(f"line {row} dangling lead")
        else:
            continue
        if seq:
            f, cm, spin, old_radius, _ = seq[-1]
            diff, rotation = paid-cm, turns-spin
            if frame < f or (abs(diff) > .001 and diff*rotation <= 0):
                raise ValueError(f"line {row} reverse or stalled drum")
            if abs(diff) <= .0001 and abs(rotation) > .00001:
                raise ValueError(f"line {row} drum creep")
            if diff*(radius-old_radius) > .0001:
                raise ValueError(f"line {row} layers changed the wrong way")
        seq.append((frame, paid, turns, radius, int(fields["first"])))
    if active or len(done) != expected_runs:
        raise ValueError(f"expected {expected_runs} closed runs")
    for seq in done:
        if not seq:
            raise ValueError("missing anchored samples")
        changes = [b[1]-a[1] for a, b in zip(seq, seq[1:]) if b[0] > a[0]]
        switches = sum(b[4] != a[4] for a, b in zip(seq, seq[1:]))
        if not (switches >= 2 and any(abs(n) <= .0001 for n in changes) and
                any(n > .01 for n in changes) and any(n < -.01 for n in changes)):
            raise ValueError("need V both ways, extension, stop and take-up on each draft")
    return len(done), sum(map(len, done))


if __name__ == "__main__":
    with Path(sys.argv[1]).open(encoding="utf-8", errors="replace") as stream:
        print("SPOOL samples pass, runs and anchored frames", *check(stream))
