"""Strict aggregate checks for the extra key-only observation mode."""
import re

TAG = "GENESIS_TILE_KEYS"
FIELDS = ("n", "start", "end", "peak", "keys", "bare", "added", "removed", "burst", "plants",
          "returned", "same", "same_bare", "matched_plants", "resized", "expired", "evicted")
PATTERN = re.compile(TAG+r" role=(host|peer) "+" ".join(k+r"=(\d{1,10})" for k in FIELDS)
                     +r" total_us=(\d{1,13}\.\d{6}) max_us=(\d{1,13}\.\d{6})")


def require(ok):
    if not ok:
        raise ValueError("Incomplete meadow key census")


def verify(text, enabled, bounds, result):
    entries = list(re.finditer(TAG+r"[^\r\n]*", text, re.I))
    if not enabled:
        require(not entries)
        return
    require(len(entries) == len(bounds) == 2)
    begin = text.index("Capture Stop requested")
    for label, row, bound in zip(("host", "peer"), entries, bounds):
        require(begin < row.start() < bound.start())
        begin = bound.end()
        m = PATTERN.fullmatch(row.group().strip())
        require(m and m[1] == label)
        data = dict(zip(FIELDS, map(int, m.groups()[1:-2]), strict=True))
        total, peak_us = map(float, m.groups()[-2:])
        base = result[label]
        n, first, last, peak = (data[k] for k in FIELDS[:4])
        added, removed = data["added"], data["removed"]
        require(n == base["rows"] and first <= 176 and last <= peak <= 176)
        require(first+added == last+removed)
        require(peak <= min(data["keys"], first+added) and data["keys"] <= peak*(n-1)+last)
        require(data["keys"]-data["bare"] == base["component_samples"] <= peak*(n-base["empty"]))
        require(base["instance_samples"] <= 1440*base["component_samples"])
        require(added <= data["keys"] and removed <= first+data["keys"]-last)
        require(data["burst"] <= min(max(first, peak), removed) and removed <= n*data["burst"])
        require(data["resized"] <= data["keys"]-added)
        require(data["same"] <= data["returned"] <= added)
        require(data["same_bare"] <= min(data["same"], data["bare"]))
        populated = data["same"]-data["same_bare"]
        require(populated <= data["matched_plants"] <= min(1440*populated, data["plants"]))
        require(data["plants"]-data["matched_plants"] <= 1440*(added-data["same"]))
        require(data["plants"] <= min(1440*added, base["instance_samples"]))
        # Up to 24 recent retirements may be carried from the trim window.
        require(data["expired"]+data["evicted"]+data["returned"] <= removed+24)
        require(peak_us <= total <= n*peak_us+(n+1)*.00000051)
        base["keys"] = dict(**data, total_us=total, max_us=peak_us, same_populated=populated,
                            returned_fraction=data["returned"]/added if added else None,
                            reusable_transforms=None, saved_bytes=None)
