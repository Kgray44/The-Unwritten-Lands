"""Summarize one complete --time replay from stdin. No game-time extrapolation."""
import json
import math
import re
from statistics import median
import sys


def checked(ok):
    if not ok:
        raise ValueError("Incomplete Windward comparison")


def summarize(text):
    lines = text.splitlines()
    checked(len(lines) == 17)
    checked(re.fullmatch(r"Windward nodes=68465 wet=\d+ projections=\d+ reaches=151 terms_bytes=8456", lines[0]))
    stock, cached = [], []
    for i, line in enumerate(lines[1:]):
        row = re.fullmatch(r"pair (\d+) (\d+\.\d{6}) (\d+\.\d{6})", line)
        checked(row and int(row[1]) == i)
        a, b = float(row[2]), float(row[3])
        checked(0 < a < math.inf and 0 < b < math.inf)
        stock.append(a)
        cached.append(b)
    delta = [a-b for a, b in zip(stock, cached)]
    pct = [100*d/a for a, d in zip(stock, delta)]
    return dict(pairs=len(delta), stock_median_ms=median(stock), prepared_median_ms=median(cached),
                saved_ms=median(delta), saved_pct=median(pct), faster=sum(d > 0 for d in delta),
                stock_first_saved_ms=median(delta[::2]), prepared_first_saved_ms=median(delta[1::2]),
                min_saved_ms=min(delta), max_saved_ms=max(delta),
                mad_ms=median(abs(d-median(delta)) for d in delta))


if __name__ == "__main__":
    try:
        raw = sys.stdin.read(4097)
        checked(len(raw) <= 4096)
        print(json.dumps(summarize(raw), indent=2, allow_nan=False))
    except ValueError:
        sys.exit("Expected one complete detached Windward timing run")
