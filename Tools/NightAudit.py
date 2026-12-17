"""Describe eight consecutive Unreal reference views. Requires numpy and Pillow.

    python -B Tools/NightAudit.py 215 --reference 191 --table
    python -B Tools/NightAudit.py 215 --crop 0 .55 1 1

Use identical camera order, exposure policy and settings. Check camera matches
in the capture logs. Statistics describe rendered RGB values. They cannot
distinguish deliberate silhouettes from lost detail, identify objects or
measure scene illuminance. Use a matched crop to isolate terrain from sky.
"""

import argparse
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image


METHOD = (
    "8-bit display RGB, luma Y rounded from .2126R + .7152G + .0722B. "
    "Black and white require all three channels at the endpoint. "
    "Near black Y <= 8 and near white Y >= 247 include endpoints. "
    "Edges are horizontal or vertical neighbours differing by >= 4 luma codes. "
    "Dark edges use only pairs with both Y <= 64. Noise also makes edges. "
    "Tint is mean blue minus red and green minus red within Y 9-64 and 192-246. "
    "Null means no eligible samples. Summary is the median across views, "
    "excluding nulls. Camera and exposure matches require independent checks."
)


def measure(rgb):
    r, g, b = np.moveaxis(rgb.astype(np.int32), -1, 0)
    y = (2126*r + 7152*g + 722*b + 5000) // 10000
    q = np.percentile(y, (5, 50, 95, 99))
    stats = dict(zip(("p05", "p50", "p95", "p99"), map(float, q)))
    stats["spread_90"] = float(q[2] - q[0])
    masks = dict(black=(r+g+b == 0), white=(r+g+b == 765),
                 near_black=y <= 8, near_white=y >= 247,
                 any_channel_255=(r == 255) | (g == 255) | (b == 255),
                 shadows=(y >= 9) & (y <= 64), highlights=(y >= 192) & (y <= 246))
    for key, mask in masks.items():
        stats[key + "_pct"] = 100 * float(mask.mean())
    for key in ("shadows", "highlights"):
        mask = masks[key]
        for channel, label in ((b, "b"), (g, "g")):
            stats[f"{key}_{label}_minus_r"] = float((channel[mask]-r[mask]).mean()) if mask.any() else None
    total = edges = dark = dark_edges = 0
    for a, c in ((y[1:], y[:-1]), (y[:, 1:], y[:, :-1])):
        edge = np.abs(a-c) >= 4
        low = (a <= 64) & (c <= 64)
        total += a.size
        edges += np.count_nonzero(edge)
        dark += np.count_nonzero(low)
        dark_edges += np.count_nonzero(low & edge)
    stats["edges_pct"] = 100*edges / total if total else None
    stats["dark_pairs_pct"] = 100*dark / total if total else None
    stats["dark_edges_pct"] = 100*dark_edges / dark if dark else None
    return {k: round(float(v), 4) if v is not None else None for k, v in stats.items()}


def audit(root, start, crop=(0., 0., 1., 1.), expected=None):
    x0, y0, x1, y1 = crop
    if not (0 <= x0 < x1 <= 1 and 0 <= y0 < y1 <= 1):
        raise ValueError("Expected normalized left top right bottom")
    views = []
    for i in range(start, start+8):
        with Image.open(root / f"ScreenShot{i:05d}.png", formats=["PNG"]) as image:
            if expected and image.size != expected:
                raise ValueError(f"Size mismatch at shot {i}")
            if image.mode not in ("RGB", "RGBA") or (
                    image.mode == "RGBA" and image.getextrema()[3] != (255, 255)):
                raise ValueError(f"Expected opaque RGB or RGBA screenshot at shot {i}")
            expected = w, h = image.size
            box = (math.floor(x0*w), math.floor(y0*h), math.ceil(x1*w), math.ceil(y1*h))
            views.append(measure(np.asarray(image.crop(box).convert("RGB"))))
    summary = {}
    for key in views[0]:
        values = [v[key] for v in views if v[key] is not None]
        summary[key] = round(float(np.median(values)), 4) if values else None
    return dict(first=start, size=expected, crop_px=box, median=summary, views=views)


def table(runs):
    fields = ("p05", "p50", "p95", "near_black_pct", "near_white_pct",
              "any_channel_255_pct", "edges_pct", "dark_edges_pct",
              "shadows_b_minus_r", "highlights_b_minus_r")
    print("view shot  p05    p50    p95    <=8%   >=247% any255% edge%  darkE% shB-R  hiB-R")
    for index in range(9):
        for run in runs:
            row = run["views"][index] if index < 8 else run["median"]
            tag = f"{index:4} {run['first'] + index:4}" if index < 8 else f" med {run['first']:4}"
            print(tag, " ".join(f"{row[k]:6.2f}" if row[k] is not None else "     -" for k in fields))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first", type=int, help="First screenshot number of the candidate")
    parser.add_argument("--reference", type=int, help="First screenshot number of the baseline")
    parser.add_argument("--root", type=Path, default=Path("Saved/Screenshots/WindowsEditor"))
    parser.add_argument("--crop", type=float, nargs=4, default=(0., 0., 1., 1.))
    parser.add_argument("--table", action="store_true")
    args = parser.parse_args()
    try:
        base = audit(args.root, args.reference, args.crop) if args.reference is not None else None
        current = audit(args.root, args.first, args.crop, base["size"] if base else None)
        if args.table:
            table([base, current] if base else [current])
        else:
            print(json.dumps(dict(method=METHOD, reference=base, candidate=current),
                             allow_nan=False, indent=2))
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
