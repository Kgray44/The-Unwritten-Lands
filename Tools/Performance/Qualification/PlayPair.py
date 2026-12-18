"""Compare two independently verified PlayRoute receipts on matching recorded eyes."""
import argparse
import json
import math
from pathlib import Path

from .PlayEvidence import timings, require


def movement(path):
    return sum(math.dist(p[:3], q[:3]) for p, q in zip(path, path[1:])) / 100


def relative(a, b):
    return dict(before=a, after=b, delta=b-a, percent=None if a == 0 else 100*(b-a)/a)


def compare(a, b):
    require(a["route"] == b["route"] and a["route"] != "boot", "Use closed fixed-step routes")
    require(a["capture_id"] != b["capture_id"] and a["trace_sha"] != b["trace_sha"], "Duplicate run")
    require(not a["checks"]["issues"] and not b["checks"]["issues"], "Unverified route")
    require(a["ac"] is True and b["ac"] is True, "Need AC power on both arms")
    require(a["profile"] == b["profile"], "Device, driver or configuration differs")
    require(a["timing"]["boot_capture"] == b["timing"]["boot_capture"], "Mixed frame clocks")
    allowed = {"normal": None, "stock": None, "dynamic-hzb": "r.Shadow.Virtual.DynamicHZB",
               "async-shadow": "r.Shadow.Virtual.AsyncProjection",
               "async-tsr": "r.TSR.AsyncCompute", "pool4": "r.PSO.PrecompileThreadPoolSizeMax"}
    if a["policy"] != b["policy"]:
        require(a["source_sha"] == b["source_sha"] and "normal" in (a["policy"], b["policy"]),
                "Do not change a build and a switch together")
        key = allowed[b["policy"]] or allowed[a["policy"]]
    else:
        key = None
    left, right = a["controls"], b["controls"]
    require(left.keys() == right.keys(), "Missing control probe")
    require({k for k in left if left[k] != right[k]} == ({key} if key else set()), "Effective policy mismatch")
    require(len(a["eye"]) == len(b["eye"]), "Missing poses")
    views = list(zip(a["eye"], b["eye"]))
    max_shift = max(math.dist(x[:3], y[:3]) for x,y in views)
    max_dir = max(max(math.dist(x[3:6], y[3:6]), math.dist(x[6:9], y[6:9])) for x,y in views)
    # At most 1 mm and about 0.006 degrees (CSV is rounded). Report any drift.
    require(max_shift <= .1 and max_dir <= .0001, "Camera paths differ")
    result = dict(route=a["route"], poses=len(views), max_shift_cm=max_shift, max_dir_chord=max_dir,
                  travel_m=movement(a["eye"]), baseline=a["source_sha"], trial=b["source_sha"],
                  policies=[a["policy"], b["policy"]], metrics={}, scopes={})
    for section in ("full", "active"):
        old, new = (x["timing"] if section == "full" else x["timing"]["active"] for x in (a,b))
        require(old["pacing"]["n"] == new["pacing"]["n"], "Interval count changed")
        result["metrics"][section] = {k:relative(old["pacing"][k], new["pacing"][k]) for k in
            ("elapsed_s", "mean_ms", "engine_hz", "median", "p95", "p99", "p999", "maximum",
             "low_1pct_hz", "low_0_1pct_hz", "over_33_3_ms", "over_50_ms")}
        if section == "active":
            for k, before in old["counters"].items():
                after = new["counters"][k]
                if before["stats"] is None or after["stats"] is None or before["blank"] or after["blank"]:
                    continue
                fields = ("mean", "maximum", "p95")
                pair = {f:relative(before["stats"][f], after["stats"][f]) for f in fields}
                if before.get("observed_ms") is not None and after.get("observed_ms") is not None:
                    for f in ("observed_ms", "ms_per_interval"):
                        pair[f] = relative(before[f], after[f])
                result["scopes"][k] = pair
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("baseline")
    parser.add_argument("candidate")
    a = parser.parse_args()
    print(json.dumps(compare(timings(a.root, a.baseline), timings(a.root, a.candidate)), allow_nan=False))
