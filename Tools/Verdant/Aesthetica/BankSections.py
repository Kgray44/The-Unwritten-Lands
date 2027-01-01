"""Audit one frozen transect per row. All lengths are in metres.

Input is a contiguous, pre-fit list of station widths measured from the true
shore, plus uppermost exposed original-mesh spans per station. Missing fits
stay empty. Supply different physical sections in separate calls. A station
proxy cannot certify a seam, wet support, material, visibility or navigation.
"""
import argparse
import json
import math
from pathlib import Path


def check(condition, why):
    if not condition:
        raise ValueError(why)


def number(x):
    check(type(x) in (float, int) and math.isfinite(x), "finite number required")
    return x


def merged(intervals):
    out = []
    for lo, hi in sorted(intervals):
        if out and lo <= out[-1][1]:
            out[-1] = out[-1][0], max(hi, out[-1][1])
        else:
            out.append((lo, hi))
    return out


def width(intervals, limit):
    return math.fsum(max(0., min(hi, limit) - lo) for lo, hi in intervals)


def audit(plan, observed):
    """No source-rock texture, shadow, wet-only or hidden layer earns dry area.

    A component key is supplied by the caller's validated connection graph.
    Absent that graph, use individual immutable seat IDs. A run requires
    successive exposed transverse intervals with positive overlap at the edge.
    """
    check(isinstance(plan, list) and plan and isinstance(observed, dict), "frozen plan")
    keys = [s["id"] for s in plan]
    check(all(isinstance(k, str) and k for k in keys) and len(set(keys)) == len(keys)
          and set(keys) == set(observed), "missing or repeated station")
    length = target = edge = near = coarse = gravel = area = first = 0.
    first_run = longest_first = 0.
    run = gap = worst = 0.
    previous = {}
    end = None
    for s in plan:
        begin, stop, w = map(number, (s["begin"], s["end"], s["width"]))
        ds = stop - begin
        check(0 < ds <= .25000001 and w > 0 and (end is None or abs(begin-end) <= 1e-7),
              "invalid station spacing or width")
        end = stop
        role = s["role"]
        check(role in ("shelf", "gravel", "protected"), "role")
        by_owner = {}
        pieces = []
        for lo, hi, owner, kind in observed[s["id"]]:
            check(isinstance(owner, str) and owner and kind in ("stone", "gravel"),
                  "only exposed original pieces")
            check(0 <= number(lo) < number(hi) <= w and role != "protected", "intrusion")
            by_owner.setdefault(owner, []).append((lo, hi))
            pieces.append((lo, hi, kind))
        if role == "protected":
            previous, gap, first_run = {}, 0., 0.
            continue
        # Inputs must have occlusion resolved first. Identical owner fragments
        # can overlap at tile boundaries, but two owners cannot own one sample.
        spans = merged((a, b) for a, b, _ in pieces)
        occupied = width(spans, w)
        check(abs(occupied - math.fsum(width(merged(v), w) for v in by_owner.values())) < 1e-7,
              "resolve conflicting top owners")
        by_kind = {k: width(merged((a, b) for a, b, t in pieces if t == k), w)
                   for k in ("gravel", "stone")}
        check(abs(occupied - sum(by_kind.values())) < 1e-7, "resolve conflicting materials")
        length += ds
        target += ds * w
        edge += ds * min(1., w)
        area += ds * occupied
        first += ds * width(spans, 1.)
        if role == "gravel":
            gravel += ds * w
            coarse += ds * by_kind["gravel"]
        # Separate the compositional question (is the bank densely
        # occupied?) from the physical question (does a seam connect it?).
        first_run = first_run + ds if width(spans, 1.) >= .5 * min(w, 1.) else 0.
        longest_first = max(longest_first, first_run)
        at_edge = width(spans, .5) > 1e-8
        near += ds if at_edge else 0.
        gap = 0. if at_edge else gap + ds
        worst = max(worst, gap)
        current = {}
        for owner, parts in by_owner.items():
            for lo, hi in merged(parts):
                if lo >= 1.:
                    continue
                hi = min(hi, 1.)
                before = max((r for a, b, r in previous.get(owner, ())
                              if max(a, lo) < min(b, hi)), default=0.)
                current.setdefault(owner, []).append((lo, hi, before + ds))
                run = max(run, before + ds)
        previous = current
    check(length > 0 and target > 0 and edge > 0, "no eligible shore")
    within = lambda x, lo, hi: lo - 1e-8 <= x <= hi + 1e-8
    flags = {"near": within(near/length, .8, 1.), "first": within(first/edge, .7, .9),
             "footprint": within(area/target, .55, .75), "gap": worst <= .60000001,
             "run": run >= 14.99999999}
    if gravel:
        flags["gravel"] = within(coarse/gravel, .6, .8)
    return dict(length_m=length, target_m2=target, exposed_m2=area, near_fraction=near/length,
                first_metre_fraction=first/edge, footprint_fraction=area/target,
                gravel_fraction=coarse/gravel if gravel else None, owner_run_proxy_m=run,
                longest_edge_gap_m=worst, dense_front_proxy_m=longest_first, outside_study=[k for k, v in flags.items() if not v],
                visual_acceptance=False, wet_proof=False)


def survey(regions):
    """Capacity screen on pre-fit profiles. A sparse export never fills in gaps."""
    out = []
    for r in regions:
        rows = sorted(r["stations"], key=lambda s: s["begin"])
        end, opportunity, longest, current = None, 0., 0., 0.
        seen = set()
        for row in rows:
            a, b, available, desire, wet, start = (number(row[k]) for k in
                ("begin", "end", "supported_width", "art_width", "wet_shallow_width", "dry_start"))
            check(row["id"] and row["id"] not in seen and b > a and
                  min(available, desire, wet, start) >= 0 and (end is None or a >= end - 1e-7),
                  "invalid survey station")
            seen.add(row["id"])
            if end is None or abs(a-end) > 1e-7:
                current = 0.
            end = b
            dry = min(available, desire)
            opportunity += dry * (b-a)
            # Preliminary paired opportunity only. The dry solver must still
            # admit a whole footprint and the wet solver all authority checks.
            current = current + (b-a) if dry >= 1 and wet >= .35 and start <= .5 else 0.
            longest = max(longest, current)
        check(len(rows) <= r["station_count"] and longest <= number(r["length"]) + 1e-6,
              "inconsistent reach")
        out.append(dict(region=r["region"], supplied=len(rows), total=r["station_count"],
                        surveyed_dry_proxy_m2=opportunity, paired_opportunity_m=longest,
                        wet_proof=False, coverage_proof=False))
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path)
    parser.add_argument("--survey", action="store_true")
    args = parser.parse_args()
    data = json.loads(args.report.read_text(encoding="utf-8-sig"))
    value = survey(data["regions"]) if args.survey else audit(data["plan"], data["observed"])
    print(json.dumps(value, allow_nan=False, indent=2))


if __name__ == "__main__":
    main()
