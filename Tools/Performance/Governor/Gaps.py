"""Account for missing local memory observations in a validated UE CSV window."""
import math
import re


LOCAL = ("GPUMem/LocalUsedMB", "GPUMem/LocalBudgetMB")
SYSTEM = ("GPUMem/SystemUsedMB", "GPUMem/SystemBudgetMB")
DRAW = ("RHI/DrawCalls", "RHI/PrimitivesDrawn")
WATER = ("DrawCall/SingleLayerWater", "DrawCall/SingleLayerWaterDepthPrepass")
COUNT = re.compile(r"COUNTS/GPUMem/([^/]+)/Local(Used|Budget)MB")


def account(header, rows, trim=5, *, paired_draws=False):
    """Use reported frame intervals. A zero gauge never proves recovery."""
    if type(trim) is not int or trim < 0 or len(rows) <= trim*2 or header.count("FrameTime") != 1:
        raise ValueError("Missing interval")
    fields = ("FrameTime", *LOCAL, *SYSTEM, *DRAW, *WATER)
    # A paired CSV can append a second block of per-pass draw columns.
    # Do not select, add or equate them. Keep independent memory/RHI gauges.
    ambiguous = (paired_draws and header.count("DrawCall/Basepass") == 2
                 and all(header.count(key) == 2 for key in WATER))
    indices = {}
    counts = {}
    for i, key in enumerate(header):
        if ambiguous and key in WATER:
            continue
        if key in fields:
            if key in indices:
                raise ValueError("Duplicate gauge")
            indices[key] = i
        elif match := COUNT.fullmatch(key):
            pair = counts.setdefault(match[1], {})
            if match[2] in pair:
                raise ValueError("Duplicate write counter")
            pair[match[2]] = i

    def read(row, index):
        if index is None or index >= len(row) or row[index] == "":
            return None
        v = float(row[index])
        if not math.isfinite(v) or not 0 <= v < 2**44 or 0 < v < 1e-12:
            raise ValueError("Invalid gauge")
        return v

    def writes(row, local):
        if not counts:
            return "unavailable"
        total = 0
        incomplete = unbalanced = False
        for pair in counts.values():
            u, b = [read(row, pair.get(key)) for key in ("Used", "Budget")]
            if any(v is not None and (not v.is_integer() or v >= 2**31) for v in (u, b)):
                raise ValueError("Invalid write count")
            if u is None or b is None:
                incomplete = True
            elif u != b:
                unbalanced = True
            else:
                total += int(u)
        if incomplete or unbalanced:
            return "incomplete" if incomplete else "unbalanced"
        if not total:
            return "conflict" if any(local) else "no_records"
        if not all(local):
            return "records_without_usable_pair"
        return "one_each" if total == 1 else "multiple_each"

    kinds = dict(positive=0, both_zero=0, one_zero=0, missing=0)
    tally = {}
    groups = {name: dict(rows=0, ms=0., at_least_25=0, all_four_zero=0, rhi_positive=0, water_zero=0,
                         water_positive=0, water_other=0) for name in ("usable", "unknown")}
    longest = run = before = None
    runs = 0
    for i in range(trim, len(rows)-trim):
        row = rows[i]
        ms, used, budget, su, sb, draws, prims, water, depth = [read(row, indices.get(k)) for k in fields]
        if not ms or ms >= 1e9:
            raise ValueError("Invalid frame interval")
        local = used, budget
        kind = ("missing" if None in local else "positive" if all(local) else
                "one_zero" if any(local) else "both_zero")
        kinds[kind] += 1
        label = writes(row, local)
        tally[label] = tally.get(label, 0)+1
        good = kind == "positive"
        group = groups["usable" if good else "unknown"]
        group["rows"] += 1
        group["ms"] += ms
        group["at_least_25"] += ms >= 25
        group["all_four_zero"] += used == budget == su == sb == 0
        group["rhi_positive"] += bool(draws and prims)
        group["water_zero" if water == depth == 0 else
              "water_positive" if water and depth else "water_other"] += 1
        if good:
            before = dict(raw=i, pct=100*used/budget)
            if run:
                run["after"] = before
                run = None
        else:
            if run is None:
                runs += 1
                run = dict(first_raw=i, ms=0., before=before, after=None)
            run["last_raw"] = i
            run["ms"] += ms
            if longest is None or run["ms"] > longest["ms"]:
                longest = run
    duration = groups["usable"]["ms"] + groups["unknown"]["ms"]
    return dict(trim_each=trim, ambiguous_water_draws=bool(ambiguous),
                local=kinds, groups=groups, usable_ms_pct=100*groups["usable"]["ms"]/duration,
                unknown_runs=runs, longest_unknown=longest, count_threads=len(counts), record_counts=tally)
