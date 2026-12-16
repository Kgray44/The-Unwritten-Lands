"""Measure temporal changes in a fixed-view PNG burst. Requires Pillow and numpy.

    python -B Tools/WindMotion.py active/*.png --still still/*.png --crop .2 .1 .8 .6 --interval .4

Use identical camera, exposure, lighting, clock progression and render settings.
For the control disable foliage motion alone. Choose normalized left, top, right,
bottom around grass or needles. Avoid sky, moving water, player and HUD. Supply
frames in time order. Globs sort by name, as in Unreal's numbered screenshots.
No pixel change statistic identifies wind by itself or measures physical speed.
"""

import argparse
import glob
import json
import math
from pathlib import Path
from statistics import median

import numpy as np
from PIL import Image


def paths(patterns):
    result = []
    for name in patterns:
        matches = sorted(glob.glob(str(name))) if glob.has_magic(str(name)) else [name]
        if not matches:
            raise ValueError(f"No frames matched {name}")
        result.extend(Path(p) for p in matches)
    return result


def pixels(path, crop, expected_size):
    with Image.open(path, formats=["PNG"]) as image:
        if expected_size and image.size != expected_size:
            raise ValueError("All frames must have identical dimensions")
        x0, y0, x1, y1 = crop
        if not (0 <= x0 < x1 <= 1 and 0 <= y0 < y1 <= 1):
            raise ValueError("Expected normalized left top right bottom")
        w, h = image.size
        box = (math.floor(w*x0), math.floor(h*y0), math.ceil(w*x1), math.ceil(h*y1))
        return image.size, box, np.asarray(image.crop(box).convert("L"), dtype=np.int16)


def measure(files, crop=(0., 0., 1., 1.), threshold=8, interval=None):
    """Keep only the preceding frame and the union of changed pixels."""
    if len(files) < 2:
        raise ValueError("Need two or more frames in each burst")
    if not 1 <= threshold <= 255:
        raise ValueError("Threshold must be in [1,255]")
    if interval is not None and (not math.isfinite(interval) or interval <= 0):
        raise ValueError("Supply the actual positive sampling interval in seconds")
    size, box, prev = pixels(files[0], crop, None)
    union = np.zeros_like(prev, dtype=bool)
    pairs = []
    for i, path in enumerate(files[1:], 1):
        _, _, current = pixels(path, crop, size)
        delta = current - prev
        # Remove a uniform brightness shift. Shadows and exposure changes
        # elsewhere in the scene can still move edges or change contrast.
        shift = int(np.median(delta))
        diff = np.abs(delta - shift)
        changed = diff >= threshold
        union |= changed
        pairs.append(dict(end_frame=i, brightness_shift=shift,
                          mean_abs=float(diff.mean()), p99=float(np.percentile(diff, 99)),
                          changed_pct=100*float(changed.mean()),
                          duplicate=not bool(delta.any())))
        prev = current
    return {
        "size": size, "box_px": box, "frames": len(files),
        "supplied_interval_s": interval,
        "duration_s": interval*len(pairs) if interval else None,
        "duplicate_pairs": sum(p["duplicate"] for p in pairs),
        "median_mean_abs": median(p["mean_abs"] for p in pairs),
        "median_changed_pct": median(p["changed_pct"] for p in pairs),
        "union_changed_pct": 100*float(union.mean()),
        "pairs": pairs,
    }


def compare(active, still):
    if active["size"] != still["size"] or active["box_px"] != still["box_px"]:
        raise ValueError("Control and active view dimensions or crops differ")
    if active["frames"] != still["frames"]:
        raise ValueError("Use equal frame counts for a control comparison")
    if active["supplied_interval_s"] != still["supplied_interval_s"]:
        raise ValueError("Control and active sampling intervals differ")
    floor = max(p["changed_pct"] for p in still["pairs"])
    above = [p["end_frame"] for p in active["pairs"] if p["changed_pct"] > floor]
    return {
        "control_max_changed_pct": floor,
        "median_change_delta_pp": active["median_changed_pct"] - still["median_changed_pct"],
        "union_change_delta_pp": active["union_changed_pct"] - still["union_changed_pct"],
        "intervals_above_control_max": len(above),
        "end_frames_above_control_max": above,
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("active", nargs="+")
    parser.add_argument("--still", nargs="+")
    parser.add_argument("--crop", nargs=4, type=float, default=(0., 0., 1., 1.))
    parser.add_argument("--interval", type=float, help="Known constant interval between samples (s)")
    parser.add_argument("--threshold", type=int, default=8, help="Absolute luma change, 1 to 255")
    args = parser.parse_args()
    try:
        def run(patterns):
            return measure(paths(patterns), args.crop, args.threshold, args.interval)
        report = {"threshold": args.threshold, "active": run(args.active),
                  "method": "8-bit luma. Absolute adjacent differences after median brightness correction. "
                            "Percentages are fractions of crop area. Frame indices start at 0. "
                            "Camera, exposure, shadows and timing require independent checks."}
        if args.still:
            report["still"] = run(args.still)
            report["comparison"] = compare(report["active"], report["still"])
        print(json.dumps(report, allow_nan=False, indent=2))
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
