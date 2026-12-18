"""Closed 077 dry and interrupted-rain evidence. No timings or image scoring."""
import argparse
import re
import sys
from pathlib import Path

from . import FoamPair, Sleeve

# Core's FoamReview imports FordReview as a sibling script.
sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
try:
    import FoamReview
finally:
    sys.path.pop(0)


START, LAST = 121, 3931
BATCH = re.compile(r"GENESIS_FOAM_BATCH t=(\d{1,2}\.\d{5}) wet=([01]\.\d{6}) probes=(\d{1,3})")
WEATHER = re.compile(r"GENESIS_FLECK_WEATHER t=(\d{1,2}\.\d{5}) target=(\S+) wet=([01]\.\d{6})")
ACTIONS = ((840, "1.0"), (930, "0.12"), (990, "0.88"), (1260, "mouth"),
           (1380, "0.0"), (1455, "1.0"), (1590, "0.0"), (1680, "ford"))
TRACK = re.compile(r"GENESIS_FLECK id=([1-9]\d{0,5}) t=(\d{1,2}\.\d{4}) age=(\d\.\d{4})"
                   r" x=-?\d+\.\d{3} y=-?\d+\.\d{3} z=-?\d+\.\d{3} vx=-?\d+\.\d{3}"
                   r" vy=-?\d+\.\d{3} fade=\d\.\d{3}")


def require(ok):
    if not ok:
        raise ValueError("Incomplete or inconsistent 077 fixed-step foam evidence")


def rows(log, tag, pattern):
    for line in log.splitlines():
        if tag in line:
            m = pattern.fullmatch(line[line.index(tag):])
            require(m)
            yield m.groups()


def ticks(value, tolerance=.003):
    frame = float(value)*60
    require(abs(frame-round(frame)) <= tolerance)
    return round(frame)


def cadence(log, shower):
    counts, moisture = [], []
    for t, wet, probes in rows(log, "GENESIS_FOAM_BATCH", BATCH):
        # Full 60 Hz updates, default 0.78 * 48 rounded to 37 flecks.
        # Two samples per surviving fleck plus up to six spawn attempts.
        require(ticks(t, .0006) == START+len(counts) and 1 <= int(probes) <= 80)
        require(0 <= float(wet) <= (1 if shower else 0))
        counts.append(int(probes))
        moisture.append(wet)
    require(len(counts) == LAST-START+1)
    actions = list(rows(log, "GENESIS_FLECK_WEATHER", WEATHER))
    require(len(actions) == (len(ACTIONS) if shower else 0))
    for (t, target, wet), (tick, value) in zip(actions, ACTIONS):
        require(ticks(t, .0006) == tick and target == value and wet == moisture[tick-START])
    return counts


def witnessed(log, counts):
    # A printed age implies one successful initial sample, then a midpoint
    # and endpoint for every completed step, including hidden intervals.
    # This bound is specific to the 077 fixed clock and unmodified age loop.
    spans = {}
    for ident, t, age in rows(log, "GENESIS_FLECK ", TRACK):
        end, elapsed = ticks(t), ticks(age)
        birth = end-elapsed
        require(START <= birth < end <= LAST and 0 < elapsed < 516)
        if ident in spans:
            old, previous = spans[ident]
            require(birth == old and previous < end)
        spans[ident] = (birth, end)
    require(spans)
    # Difference array over [birth+1,end] plus a single birth sample.
    diff = [0]*(len(counts)+1)
    for birth, end in spans.values():
        diff[birth-START] += 1
        diff[birth+1-START] += 1
        diff[end+1-START] -= 2
    active = minimum = 0
    for value, probes in zip(diff, counts):
        active += value
        require(active <= probes)
        minimum += active
    return len(spans), minimum


def check(log, *, baseline=None, shower=False):
    require((baseline is None) == shower)
    command, = re.findall(r"LogInit: Command Line: (.*)", log)
    flags = command.split()
    require(all(flags.count(k) == 1 for k in ("-CheckFleckWater", "-StreamFoamAudit", "-benchmark")))
    require(flags.count("-FleckShower") == int(shower) and "-StreamFoamControl" not in flags)
    Sleeve.check(log)
    FoamReview.inspect(log)
    if baseline is not None:
        require("-CheckFleckWater" not in baseline)
        require(FoamPair.route(log, False)[:2] == FoamPair.route(baseline, False)[:2])
    FoamReview.batch(log, baseline)
    counts = cadence(log, shower)
    ids, minimum = witnessed(log, counts)
    total = sum(counts)
    # Bounds exclude the editor verification call and omit unlogged empty
    # batches. A probe may bypass the wet path before the integral is needed.
    return dict(batches=len(counts), probes=total, highest=max(counts), sampled_ids=ids,
                wet_path_minimum=minimum, fewer_calls_in_logged_batches=[minimum-len(counts), total-len(counts)],
                mouth_probes=sum(counts[1260-START:1680-START]) if shower else None,
                measured_time_ms=None, visual_equivalence=None)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    arms = parser.add_mutually_exclusive_group(required=True)
    arms.add_argument("--baseline", type=Path)
    arms.add_argument("--shower", action="store_true")
    args = parser.parse_args()
    proof = FoamPair.read(args.baseline) if args.baseline else None
    print(check(FoamPair.read(args.log), baseline=proof, shower=args.shower))
