"""Optional PIE timing. Create one PieMetrics per route, call tick() inside
the existing Slate post-tick callback, then log report() once at the end.
Wall intervals include editor overhead and are not rendered frame counters.
"""

import json
from statistics import median
from time import perf_counter_ns


def _summary(intervals):
    """Positive integer nanoseconds. Percentiles use nearest rank."""
    n = len(intervals)
    if not n:
        return {"intervals": 0}
    ordered = sorted(intervals)
    slowest = (n + 99) // 100
    elapsed = sum(ordered)
    peak = intervals.index(ordered[-1])
    return {
        "intervals": n,
        "elapsed_s": elapsed / 1e9,
        "mean_hz": n * 1e9 / elapsed,
        "median_ms": median(ordered) / 1e6,
        "p95_ms": ordered[(95 * n - 1) // 100] / 1e6,
        "p99_ms": ordered[(99 * n - 1) // 100] / 1e6,
        "low_1pct_hz": slowest * 1e9 / sum(ordered[-slowest:]),
        "over_33_3_ms": sum(x > 33_300_000 for x in ordered),
        "over_50_ms": sum(x > 50_000_000 for x in ordered),
        "max_ms": ordered[-1] / 1e6,
        "max_start_s_in_window": sum(intervals[:peak]) / 1e9,
    }


class PieMetrics:
    def __init__(self, clock=perf_counter_ns):
        self._clock = clock
        self._ticks = []
        self._overflow = False

    def tick(self):
        # Bound the buffer even if an unattended test hangs in PIE.
        if len(self._ticks) < 65537:
            self._ticks.append(self._clock())
        else:
            self._overflow = True

    def report(self):
        data = {"source": "PIE_Slate_post_tick_wall", "callbacks": len(self._ticks)}
        ticks = self._ticks
        intervals = [b - a for a, b in zip(ticks, ticks[1:])]
        if self._overflow:
            data["error"] = "sample limit exceeded"
        elif any(dt <= 0 for dt in intervals):
            data["error"] = "non-increasing timestamp"
        else:
            data["route"] = _summary(intervals)
            # The P0 route idles for one second before walking. Keep the full
            # sample above and exclude intervals straddling the cutoff here.
            data["after_1s"] = _summary([
                dt for start, dt in zip(ticks, intervals) if start - ticks[0] >= 1_000_000_000
            ])
        return "GENESIS_METRICS " + json.dumps(data, allow_nan=False)
