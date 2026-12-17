"""Compare fixed-step scalar wind fields or fixed-camera PNG sequences.

    python -B Tools/GustAudit.py trace gusts.txt --interval .1
    GustTrace display probe | python -B Tools/GustAudit.py trace - --interval .1 --display
    python -B Tools/GustAudit.py images frames/*.png --interval .4 --crop .02 .42 .36 .95

Trace rows are simultaneous scalar samples at distinct locations. Compare the
same positions, clock, seed and weather in steady conditions. Use --time-column
only for a leading timestamp in seconds. For images use a contiguous burst,
fixed exposure and identical foliage crop. Supply the actual uniform cadence.

Correlations use overlapping Pearson samples. The lag scan requires three
cycles, reports a descriptive maximum, and cannot establish periodicity.
Common weather can legitimately correlate locations. Adjacent increments help
separate shared drift from lockstep impulses. PNG activity measures absolute
luma change, so oscillation can appear twice per cycle. Shadows, contrast,
camera motion and undersampling can all affect results.
"""

import argparse
import json
import math
import sys

import numpy as np


def summary(values):
    valid = values[np.isfinite(values)]
    if not valid.size:
        return None
    return dict(n=int(valid.size), median=float(np.median(valid)),
                minimum=float(valid.min()), maximum=float(valid.max()))


def normalized(values):
    centered = values - values.mean(axis=0)
    norm = np.linalg.norm(centered, axis=0)
    # Ignore constant columns, including rounding residue in their means.
    return centered / np.where(np.ptp(values, axis=0) > 0, norm, np.nan)


def synchrony(values):
    z = normalized(values)
    pairs = np.clip((z.T @ z)[np.triu_indices(z.shape[1], k=1)], -1, 1)
    return dict(pair_r=summary(pairs), absolute_pair_r=summary(np.abs(pairs)))


def repeatability(values, interval):
    def at(lag):
        a, b = normalized(values[:-lag]), normalized(values[lag:])
        return dict(lag_s=round(lag * interval, 8),
                    r=summary(np.clip(np.sum(a * b, axis=0), -1, 1)))

    target = round(15 / interval)
    end = min(len(values) // 3, math.floor(30 / interval))
    peak = None
    for lag in range(math.ceil(10 / interval), end + 1):
        result = at(lag)
        if result["r"] and (peak is None or result["r"]["median"] > peak["r"]["median"]):
            peak = result
    return dict(near_15s=at(target) if 1 <= target <= end else None,
                highest_median_10_to_30s=peak)


def audit(values, interval):
    values = np.asarray(values, dtype=float)
    if not math.isfinite(interval) or not .02 <= interval <= 5:
        raise ValueError("Expected fixed interval between .02 and 5 seconds")
    if (values.ndim != 2 or not 8 <= len(values) <= 8192
            or not 1 <= values.shape[1] <= 64 or not np.isfinite(values).all()):
        raise ValueError("Expected 8–8192 rows of 1–64 finite measurements")
    result = dict(samples=len(values), locations=values.shape[1], interval_s=interval,
                  sample_span_s=(len(values)-1)*interval,
                  temporal_sd=summary(values.std(axis=0)),
                  constant_columns=np.flatnonzero(np.ptp(values, axis=0) == 0).tolist())
    for name, matrix in (("levels", values), ("increments", np.diff(values, axis=0))):
        result[name] = dict(synchrony=synchrony(matrix), **repeatability(matrix, interval))
    return result


def display_lag(data, interval):
    """Positive lag means the downwind sample follows the upwind one."""
    if data.shape[1]!=3:
        raise ValueError("Display needs upwind, center and downwind columns")
    span = min(len(data)//3, int(5./interval))
    pairs = {}
    for i, name in enumerate(("upwind_to_here", "here_to_downwind")):
        a,b = data[:,i], data[:,i+1]
        def correlation(lag):
            x,y = (a[:-lag], b[lag:]) if lag>0 else (a[-lag:], b[:lag]) if lag<0 else (a,b)
            return float(normalized(x) @ normalized(y))
        values = [(lag,correlation(lag)) for lag in range(-span,span+1)]
        valid = [(lag,r) for lag,r in values if math.isfinite(r)]
        if not valid:
            pairs[name] = None
            continue
        lag,r = max(valid, key=lambda entry: (entry[1],-abs(entry[0])))
        pairs[name] = dict(lag_s=round(lag*interval,8), r=r, simultaneous_r=values[span][1])
    return pairs


def trace(stream, interval, time_column=False, display=False):
    data = np.loadtxt(stream, ndmin=2, max_rows=8193)
    if time_column:
        if not np.allclose(np.diff(data[:, 0]), interval, atol=1e-5, rtol=1e-3):
            raise ValueError("Timestamps do not match the specified cadence")
        data = data[:, 1:]
    report = audit(data, interval)
    if display:
        report["display"] = display_lag(data, interval)
    return report


def images(patterns, crop, interval):
    if __package__:
        from .WindMotion import paths, pixels
    else:
        from WindMotion import paths, pixels

    files = paths(patterns)
    if not 9 <= len(files) <= 8193:
        raise ValueError("Expected 9–8193 frames of one continuous burst")
    size, box, previous = pixels(files[0], crop, None)
    height, width = previous.shape
    if min(height, width) < 6:
        raise ValueError("Crop too small for 3 by 3 tiles")
    activity = []
    duplicates = 0
    for path in files[1:]:
        _, _, current = pixels(path, crop, size)
        delta = current - previous
        duplicates += int(not delta.any())
        residual = np.abs(delta - np.median(delta))
        activity.append([tile.mean() for band in np.array_split(residual, 3)
                         for tile in np.array_split(band, 3, axis=1)])
        previous = current
    return dict(audit(activity, interval), box_px=box, frames=len(files),
                duplicate_pairs=duplicates, mean_activity=float(np.mean(activity)),
                unit="Mean absolute luma change per 3x3 grid tile after common median shift")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(required=True, dest="mode")
    field = modes.add_parser("trace")
    field.add_argument("file", help="Whitespace table or - for stdin")
    field.add_argument("--time-column", action="store_true")
    field.add_argument("--display", action="store_true", help="Scan three gust bars for +/- 5 s lag")
    burst = modes.add_parser("images")
    burst.add_argument("frames", nargs="+")
    burst.add_argument("--crop", nargs=4, type=float, default=(0., 0., 1., 1.))
    for mode in (field, burst):
        mode.add_argument("--interval", required=True, type=float)
    args = parser.parse_args()
    try:
        if args.mode == "trace":
            source = sys.stdin if args.file == "-" else args.file
            report = trace(source, args.interval, args.time_column, args.display)
        else:
            report = images(args.frames, args.crop, args.interval)
        print(json.dumps(report, allow_nan=False, indent=2))
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
