"""Inspect directional bands and repeated spacing in two fixed-camera bursts.

    python -B Tools/WavePattern.py 628 --reference 561
    python -B Tools/WavePattern.py 730 --count 2 --crop .57 .49 .97 .75

Requires numpy and Pillow. Use the same camera, render settings, weather and
exposure. Keep the horizon and land out of the crop. Each PNG is measured
independently. Distances are in image pixels, not world units.
"""

import argparse
import json
from pathlib import Path

import numpy as np

if __package__:
    from .WindMotion import pixels
else:
    from WindMotion import pixels


BANDS = ((6, 16), (16, 40), (40, 96))
METHOD = (
    "Median over frames, by wavelength band in px. Hann-windowed luma after "
    "weighted mean removal. Alignment is the normalized second angular moment "
    "of power, near 1 for parallel stripes and near 0 for dispersed directions "
    "or balanced perpendicular waves. Repeat is the strongest autocorrelation "
    "peak across the stripes after a sign change, within the wavelength band. "
    "Zero if absent. Band filtering alone can create a peak. Interpret with "
    "RMS contrast, crop and matched controls. Perspective, rain, spray and "
    "reflections can change all three measurements."
)


def measure(gray):
    height, width = gray.shape
    if min(gray.shape) < 2*BANDS[-1][1]:
        raise ValueError("Use a crop at least 192 px on each side")
    window = np.hanning(height)[:, None] * np.hanning(width)
    center = (gray * window).sum() / window.sum()
    power = np.abs(np.fft.fft2((gray-center)*window))**2
    power /= gray.size * (window**2).sum()
    fy, fx = np.fft.fftfreq(height)[:, None], np.fft.fftfreq(width)[None, :]
    freq = np.hypot(fx, fy)
    result = {}
    for low, high in BANDS:
        label = f"{low}-{high}px"
        row, col = np.nonzero((freq > 1/high) & (freq <= 1/low))
        weight = power[row, col]
        variance = weight.sum()
        if variance < 1e-12:
            result[label] = None
            continue
        weight /= variance
        x, y = fx[0, col], fy[row, 0]
        moment = np.sum(weight * ((x+1j*y) / freq[row, col])**2)
        angle = np.angle(moment)/2
        projected = x*np.cos(angle) + y*np.sin(angle)
        # Inverse Fourier transform along the dominant stripe normal.
        # Include adjacent lags outside each band for local-peak detection.
        ac = np.array([np.sum(weight*np.cos(2*np.pi*lag*projected))
                       for lag in range(high+2)])
        peaks = [lag for lag in range(low, high+1)
                 if ac[lag] > 0 and ac[lag-1] < ac[lag] >= ac[lag+1]
                 and ac[:lag].min() < 0]
        best = max(peaks, key=ac.__getitem__) if peaks else None
        result[label] = dict(alignment=float(abs(moment)),
                             repeat=float(ac[best]) if best else 0.,
                             lag_px=best, rms=float(np.sqrt(variance)))
    return result


def summarize(frames):
    summary = {}
    for label in frames[0]:
        valid = [frame[label] for frame in frames if frame[label] is not None]
        band = dict(frames=len(valid), peaks=sum(v["lag_px"] is not None for v in valid))
        for key in ("alignment", "repeat", "lag_px", "rms"):
            samples = [v[key] for v in valid if v[key] is not None]
            band[key] = round(float(np.median(samples)), 4) if samples else None
        summary[label] = band
    return summary


def burst(root, first, count, crop, expected=None):
    if not 1 <= count <= 64:
        raise ValueError("Supply 1–64 consecutive shots of one camera")
    frames = []
    for number in range(first, first+count):
        expected, box, gray = pixels(root / f"ScreenShot{number:05d}.png", crop, expected)
        frames.append(measure(gray))
    return dict(first=first, count=count, size=expected, box_px=box, bands=summarize(frames))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first", type=int)
    parser.add_argument("--reference", type=int)
    parser.add_argument("--count", type=int, default=10)
    parser.add_argument("--crop", nargs=4, type=float, default=(.05, .49, .95, .90))
    parser.add_argument("--root", type=Path, default=Path("Saved/Screenshots/WindowsEditor"))
    args = parser.parse_args()
    try:
        candidate = burst(args.root, args.first, args.count, args.crop)
        result = dict(method=METHOD, candidate=candidate)
        if args.reference is not None:
            result["reference"] = burst(args.root, args.reference, args.count,
                                        args.crop, candidate["size"])
        print(json.dumps(result, allow_nan=False, indent=2))
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
