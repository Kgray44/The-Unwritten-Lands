"""Matched 083 water diagnostics. Read-only, opaque to the quality advisor.

Run with the evidence directory and original screenshot directory. The two
water windows come from Tools/WaterEdges.py. All other views use a sparse
whole-frame sample for context, without assigning pixels to water or casters.
"""
import argparse
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path

from . import WaterControls
from .FordReturn import require

# SHA256 over the ordered name and binary file digest of all fourteen PNGs.
# Pins identify the local archive at inspection, not the original capture time.
PINS = {
    "Native": "5df218a54704c086d61db5a10067204ed724b7096c601a64c5824d70702409f9",
    "SoftShadow": "9b1ae5fba41c6b2a94be1f791944c521185f57b3f18cf6d3eae181a524d69d20",
    "NoReflection": "47a92b1bc3e5dfbb1275d04470ed761f649383c3793d0f96249a8bf78327b03e",
    "Sky": "dd3e3235878bd57469187c17895461f948dcc427d536f3282eaaf3df2c34a47d",
    "Filter": "2f3b8a0ab1868ba9170c250a89dc44860e0618acc43461ba4f57620d2dc940b7",
}
WINDOWS = {"rock": (1140, 585, 1260, 760), "side": (982, 695, 1130, 865)}
GROUPS = {"rock": (0, 1, 2), "high": (3, 4, 5), "turn": (6,), "side": (7, 8, 9),
          "high_return": (10, 11, 12), "turn_return": (13,)}
LIMIT = 8 << 20


def verified(folder, arm, rows):
    require(len(rows) == 14 and arm in PINS, "archive")
    data, digest = [], sha256()
    for name, _ in rows:
        with (folder/(name+".png")).open("rb") as stream:
            raw = stream.read(LIMIT+1)
        require(0 < len(raw) <= LIMIT, "frame size")
        digest.update(name.encode("ascii")+sha256(raw).digest())
        data.append(raw)
    require(digest.hexdigest() == PINS[arm], "changed image set")
    return data


def observe(raw, action):
    from PIL import Image
    import numpy as np

    with Image.open(BytesIO(raw), formats=["PNG"]) as image:
        require(image.mode == "RGBA" and image.size == (2048, 1280), "frame format")
        rgb = np.asarray(image)[:, :, :3]
        if action in WINDOWS:
            x0, y0, x1, y1 = WINDOWS[action]
            values = rgb[y0:y1, x0:x1]
        else:
            values = rgb[2::4, 2::4]
        # Encoded RGB weights match WaterEdges. No display or linear-light claim.
        return values @ np.array([.2126, .7152, .0722], dtype=np.float32)


def measure(a, b):
    """Paired differences at matching times. Never subtract one pose from another."""
    import numpy as np

    require(a.shape == b.shape and a.ndim == 3 and len(a) in (1, 3), "unmatched windows")
    delta = b.astype(np.float64)-a
    require(delta.size and np.isfinite(delta).all(), "unusable sample")
    changes = np.abs(delta)
    out = dict(mean_abs=round(float(changes.mean()), 4),
               p95_abs=round(float(np.percentile(changes, 95)), 4))
    if len(delta) == 3:
        # A persistent signed change must clear the threshold at the same
        # coordinates in all three exposures. Neither sign may reverse.
        out["consistent_percent"] = {
            threshold: round(100*float(((delta > threshold).all(axis=0) |
                                        (delta < -threshold).all(axis=0)).mean()), 4)
            for threshold in (4, 8, 16)}
    return out


def analyze(logs, folder):
    import numpy as np

    records = WaterControls.read_all({arm: logs/f"083-{arm}.log" for arm in PINS})
    samples = {}
    for arm, rows in records.items():
        samples[arm] = [observe(data, pose["action"]) for data, (_, pose) in
                        zip(verified(folder, arm, rows), rows, strict=True)]
    result = {}
    for name, indices in GROUPS.items():
        arrays = {arm: np.stack([frames[i] for i in indices]) for arm, frames in samples.items()}
        result[name] = dict(
            region="water window" if name in WINDOWS else "whole frame, stride four",
            frames=len(indices), pixels_per_frame=arrays["Native"][0].size,
            contrast={k: round(float(x.std(dtype=np.float64)), 4) for k, x in arrays.items()},
            vs_native={k: measure(arrays["Native"], x) for k, x in arrays.items() if k != "Native"},
            sky_vs_composite_off=measure(arrays["Sky"], arrays["NoReflection"]))
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", type=Path)
    parser.add_argument("frames", type=Path)
    args = parser.parse_args()
    print(json.dumps(analyze(args.logs, args.frames), indent=2, allow_nan=False))
