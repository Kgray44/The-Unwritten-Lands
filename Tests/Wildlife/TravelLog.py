"""Check Windward -WildTravel -WildsAudit in a stand-alone editor walk.

Use the same 24 Hz meadow walk for both arguments. Long reaches must
show actual additional travel in the second log, not just extra capacity.
"""
import argparse
from collections import defaultdict
import math
from pathlib import Path
import re
from statistics import median


def measure(path):
    data = path.read_text(encoding="utf-8", errors="replace")
    assert "Log file closed" in data and "GENESIS_ISLAND digest=84a44bd3" in data
    assert not re.search(r"Fatal error|Ensure condition failed|: Error:", data)
    checks = re.findall(r"WILDS_POOL checks=(\d+) invalid=(\d+) minBedCm=([-\d.]+) minSurfaceCm=([-\d.]+)", data)
    assert checks and all(int(n) > 0 and int(bad) == 0 and min(float(b), float(s)) > 0
                          for n, bad, b, s in checks)
    fish = defaultdict(list)
    for key, t, x, y, valid in re.findall(
            r"WILDS_PATH kind=4 id=(\d+) time=([\d.]+) xyz=([-\d.]+),([-\d.]+),[-\d.]+ valid=(\d)", data):
        assert valid == "1", key
        fish[key].append((float(t), complex(float(x), float(y)) * .01))
    assert len(fish) >= 6
    for key, rows in fish.items():
        for (t, a), (u, b) in zip(rows, rows[1:]):
            assert u > t and math.isfinite(abs(b-a)), key
    return fish


def ranges(fish):
    result = {}
    for key, rows in fish.items():
        if rows[-1][0] - rows[0][0] >= 8:
            result[key] = max(abs(a-b) for _, a in rows for _, b in rows)
    assert len(result) >= 6
    print(f"{len(result)} fish, median {median(result.values()):.2f} m, longest {max(result.values()):.2f} m")
    return result


def compare(before, after):
    # Several fish leave draw range at the end of the walk. Compare only
    # common time intervals for the same stable identities.
    both = [{}, {}]
    for key in before.keys() & after.keys():
        a, b = before[key], after[key]
        left = max(a[0][0], b[0][0])
        right = min(a[-1][0], b[-1][0])
        for matched, samples in zip(both, (a, b)):
            matched[key] = [row for row in samples if left <= row[0] <= right]
    common = [k for k in both[0] if all(len(arm[k]) > 1 and arm[k][-1][0]-arm[k][0][0] >= 8
                                       for arm in both)]
    old, new = [ranges({k: arm[k] for k in common}) for arm in both]
    assert max(new.values()) > 5.4, "no recorded fish exceeded the original reach"
    assert median(new.values()) > median(old.values()), "median travel did not increase"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control", type=Path)
    parser.add_argument("candidate", type=Path, nargs="?")
    args = parser.parse_args()
    baseline = measure(args.control)
    if args.candidate:
        compare(baseline, measure(args.candidate))
    else:
        ranges(baseline)
