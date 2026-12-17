"""Check per-role, trimmed tile stage totals against the independent key census."""
import re

from . import KeyReceipt

TAG = "GENESIS_TILE_STAGES"
COUNTS = ("n", "updates", "scans", "removed", "destroyed", "generated", "batches", "plants")
COSTS = ("update", "peak", "retire", "place", "setup", "reg", "submit")
LINE = re.compile(TAG+r" role=(host|peer)"+"".join(" "+k+r"=(\d{1,10})" for k in COUNTS)
                  +"".join(" "+k+r"=(\d{1,13}\.\d{6})" for k in COSTS))


def require(ok):
    if not ok:
        raise ValueError("Invalid or misaligned meadow stage accounting")


def verify(text, enabled, bounds, result):
    entries = list(re.finditer(TAG+r"[^\r\n]*", text, re.I))
    if not enabled:
        require(not entries)
        return
    keys = list(re.finditer(KeyReceipt.TAG+r"[^\r\n]*", text, re.I))
    require(len(entries) == len(keys) == len(bounds) == 2)
    start = text.index("Capture Stop requested")
    for label, row, key, bound in zip(("host", "peer"), entries, keys, bounds):
        require(start < row.start() < key.start() < bound.start())
        start = bound.end()
        parts = LINE.fullmatch(row.group().strip())
        require(parts and parts[1] == label)
        values = parts.groups()[1:]
        counts = dict(zip(COUNTS, map(int, values[:len(COUNTS)]), strict=True))
        times = dict(zip(COSTS, map(float, values[len(COUNTS):]), strict=True))
        n, updates, scans, removed, destroyed, generated, batches, plants = counts.values()
        base = result[label]["keys"]
        require(n == base["n"] and 0 < updates <= n and scans <= updates)
        require(removed == base["removed"] and generated == base["added"] and plants == base["plants"])
        require(base["resized"] == 0 and destroyed <= removed <= scans*base["burst"])
        require(batches <= generated <= scans*4 and batches <= plants <= 1440*batches)
        require(base["same_populated"] <= batches and base["same_bare"] <= generated-batches)
        require(batches <= result[label]["component_samples"] and generated-batches <= base["bare"])
        # At the trim boundary all starting keys could be bare, or all populated.
        require(destroyed <= base["start"]+batches and removed-destroyed <= base["start"]+generated-batches)
        require(max(0, destroyed-batches)+max(0, removed-destroyed-generated+batches) <= base["start"])
        total, peak = times["update"], times["peak"]
        require(peak <= 6.e7 and peak <= total <= updates*peak+(updates+1)*.00000051)
        require(sum(times[k] for k in COSTS[2:]) <= total+.00001)
        calls = dict(retire=removed, place=generated, setup=batches, reg=batches, submit=batches)
        require(all(num or not times[k] for k, num in calls.items()))
        result[label]["stages"] = dict(
            **counts, idle_frames=n-updates, unchanged=updates-scans, bare_additions=generated-batches,
            elapsed_us=times, mean_update_us=total/updates, mean_per_view_frame_us=total/n,
            per_call_us={k: times[k]/num if num else None for k, num in calls.items()},
            gpu_us=None, deferred_release_us=None, saved_us=None)
