"""Print a focused integration patch or replay the two cosmetic runup clocks.

Never edits the checkout. Core can review the diff against its current Island.
"""
import argparse
import difflib
from itertools import cycle
from pathlib import Path
from struct import pack, unpack
import sys


def patch(root):
    signature = "ApplyWeather(double Time, double Now)"
    edits = {
        "Horizon.h": [(signature, "ApplyWeather(double Time, double Now, float Elapsed)")],
        "Island.cpp": [
            ("ApplyWeather(Clock ? Clock->GetServerWorldTimeSeconds() : Now,Now);",
             "ApplyWeather(Clock ? Clock->GetServerWorldTimeSeconds() : Now,Now,0.f);"),
            ("ApplyWeather(Time,Now);", "ApplyWeather(Time,Now,DeltaSeconds);"),
            (signature, "ApplyWeather(double Time, double Now, float Elapsed)"),
            ("HighWater-GetWorld()->GetDeltaSeconds()*.8f",
             "HighWater-FMath::Max(Elapsed,0.f)*.8f"),
        ],
    }
    result = []
    for name, replacements in edits.items():
        path = "Source/UnwrittenLands/" + name
        old = new = (root / path).read_text(encoding="utf-8")
        for before, after in replacements:
            if old.count(before) != 1:
                raise ValueError(f"Reinspect {name} before integration")
            new = new.replace(before, after)
        result.extend(difflib.unified_diff(old.splitlines(True), new.splitlines(True),
                                           "a/" + path, "b/" + path))
    return "".join(result)


def f32(value):
    return unpack("f", pack("f", value))[0]


def step(line, target, dt):
    return max(target, f32(line - f32(f32(max(0., dt)) * f32(.8))))


def replay(rates, seconds=30):
    # One established .1 s actor tick, scheduled at the first available
    # frame at/after each deadline. Simulated game time, no real sleeping.
    current = candidate = 84.
    now = last = 0.
    ticks = 0
    for hz in cycle(rates):
        frame = min(1. / hz, seconds - now)
        now += frame
        if now + 1.e-9 >= (ticks + 1) / 10:
            ticks += 1
            current = step(current, 21., frame)
            candidate = step(candidate, 21., now - last)
            last = now
        if now + 1.e-9 >= seconds:
            break
    return ticks, 84. - current, 84. - candidate


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--patch", type=Path, metavar="CHECKOUT")
    args = parser.parse_args()
    if args.patch:
        sys.stdout.buffer.write(patch(args.patch).encode("utf-8"))
    else:
        for rate in ((30,), (60,), (120,), (165,), (30, 165, 48, 60, 120)):
            print(rate, "ticks, original cm, candidate cm", replay(rate))
