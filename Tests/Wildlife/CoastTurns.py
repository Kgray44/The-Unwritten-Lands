"""Check bidirectional coastal turns in the fixed Windward camera trial."""
from collections import defaultdict
import math
from pathlib import Path
import re
import sys


def turns(samples):
    # All three Windward transects run north/south. Count a reversal
    # only after 8 m of alongshore movement on each side of the apex.
    # Use a one-second chord to read the cross-shore sign at the apex.
    at = 0
    direction = 0
    banks = []
    for i, (t, p) in enumerate(samples):
        if i and not 0 < t - samples[i-1][0] < .3:
            at, direction = i, 0
            continue
        dy = (p - samples[at][1]).imag
        if not direction:
            if abs(dy) > 800:
                direction = 1 if dy > 0 else -1
                at = i
        elif direction * dy > 0:
            at = i
        elif direction * dy < -800:
            time = samples[at][0]
            before = next((q for u, q in reversed(samples[:at]) if time-u >= .5), None)
            after = next((q for u, q in samples[at:i+1] if u-time >= .5), None)
            if before is not None and after is not None:
                cross = (after - before).real
                if abs(cross) > 75:
                    banks.append("L" if direction * cross < 0 else "R")
            direction = -direction
            at = i
    return "".join(banks)


def read(log):
    by_id = defaultdict(list)
    for key, t, x, y, valid in re.findall(
            r"WILDS_PATH kind=0 id=(\d+) time=([\d.]+) xyz=([-\d.]+),([-\d.]+),[-\d.]+ valid=(\d)", log):
        point = complex(float(x), float(y))
        assert valid == '1' and math.isfinite(abs(point))
        by_id[key].append((float(t), point))
    return {k: turns(v) for k, v in by_id.items()}


if __name__ == '__main__':
    text = Path(sys.argv[1]).read_text(errors="replace")
    assert "GENESIS_ISLAND digest=84a44bd3" in text and "Log file closed" in text
    assert "WILDS_COAST done" in text and not re.search(
        r"Fatal error|: Error:|Ensure condition failed|WILDS_LENS displaced", text)
    shots = re.findall(r"WILDS_SHOT coast frame=(\d+) .*? eye=(.*)", text)
    assert len(shots) == 432 and len(set(re.sub(r'0x[0-9a-fA-F]+', '', row[1]) for row in shots)) == 1
    results = read(text)
    print("Bank sequences", results)
    assert len(results) >= 6
    assert sum(set(s) == {'L', 'R'} for s in results.values()) >= 6
