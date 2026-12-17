"""Offline B05 representation study. Run from the repository root, never in Unreal."""
import argparse
import json
import math
from pathlib import Path
import sys
from unittest.mock import patch

import numpy as np


def profiles():
    # Same offline import as TestFirRange. Only the geometry constructors run.
    with patch.dict(sys.modules, {"unreal": object()}), patch.object(
            sys, "path", [str(Path(__file__).resolve().parents[3]), *sys.path]):
        from Fir import _fir
        shapes = [_fir(level) for level in (0, 2, 3)]
    # Slice triangle edges every half metre, compare both outer edges at 12 yaws.
    # These are opaque geometric envelopes. No material coverage or self-occlusion.
    yaw = np.arange(12) * math.pi / 12
    outlines = []
    for mesh in shapes:
        xyz = np.array(mesh.points)[mesh.faces] * .01
        a = xyz.reshape(-1, 3)
        b = np.roll(xyz, 1, axis=1).reshape(-1, 3)
        bands = []
        for z in np.arange(.25, 10, .5):
            cut = (a[:, 2] < z) != (b[:, 2] < z)
            u = a[cut]
            d = b[cut] - u
            t = (z - u[:, 2]) / d[:, 2]
            x, y = (u[:, :2] + d[:, :2] * t[:, None]).T
            projected = x[:, None]*np.cos(yaw) + y[:, None]*np.sin(yaw)
            bands.append([projected.min(axis=0), projected.max(axis=0)])
        outlines.append(np.array(bands))
    near, mid, far = outlines
    offsets = np.abs(np.stack([near-mid, near-far, mid-far]))
    return dict(faces=[len(m.faces) for m in shapes],
                height_m=max(p[2] for p in shapes[0].points)*.01,
                pairs=["0-to-2", "0-to-3", "2-to-3"],
                p95_outer_delta_m=np.percentile(offsets, 95, axis=(1, 2, 3), method="inverted_cdf").tolist(),
                max_outer_delta_m=np.max(offsets, axis=(1, 2, 3)).tolist())


def read(path):
    if path.stat().st_size > 1024*1024:
        raise ValueError("Expected the bounded Windward replay")
    with path.open(encoding="utf-8-sig") as stream:
        ground = np.array([float(n) for n in stream.readline().split()])
        rows = np.loadtxt(stream)
    if (ground.shape != (12,) or rows.shape != (7342, 6) or not np.isfinite(ground).all()
            or not np.isfinite(rows).all() or np.any(rows[:, 3:] <= 0)
            or len(np.unique(rows[:, :2], axis=0)) != len(rows)):
        raise ValueError("Wrong recipe or malformed transforms")
    return ground, rows


def pose(n):
    r = n % 120
    return (.72*min(r, 120-r), 1 if r < 60 else -1)


def trial(previous, radius, pixels, shift_px=0., bearing_rate=0.):
    # Entry and restoration are asymmetric. Keep the full 150 m wind guard even
    # when a new camera position or zoom arrives in one step.
    retain = (previous & (radius > 150) & (pixels <= 76.8)
              & (shift_px <= 2.) & (bearing_rate <= math.radians(2.)))
    enter = ((radius >= 162) & (pixels <= 61.44)
             & (shift_px <= 1.6) & (bearing_rate <= math.radians(1.6)))
    return retain | enter


def route(ground, rows, profile, fov, wobble=0):
    """Absolute FOV in horizontal degrees. Wobble is an optional 1 Hz perturbation."""
    x, y, z, sx, sy, sz = rows.T
    height = profile["height_m"] * sz
    # Compare LOD0 to the existing two conventional geometry options. This is
    # a sensitivity scale using the larger horizontal scale on each trunk.
    shift = np.array(profile["max_outer_delta_m"][:2])[:, None] * np.maximum(sx, sy)
    modes = ("distance", "projected", "hysteresis", "guarded_lod2")
    previous = np.zeros((len(modes), len(x)), dtype=bool)
    totals = np.zeros((len(modes), 6), dtype=np.int64)
    peak = np.zeros(len(modes), dtype=int)
    max_px = np.zeros(len(modes))
    worst_shift = np.zeros(2)
    below_two = np.zeros(2, dtype=np.int64)
    fastest = 0.
    seen_on_turn = 0
    last_visible = None
    for n in range(600):
        camera, facing = pose(n)
        eye = np.interp(camera, 4*np.arange(12), ground) + 1.7
        dx = x-camera
        radius = np.sqrt(dx*dx+y*y)
        half = math.radians(fov + wobble*math.sin(math.tau*n/10))*.5
        focal = 1280/math.tan(half)
        # A level camera sees a vertical object at the edge as larger than on
        # axis. Use the edge depth at this radius for every yaw, even offscreen.
        edge = focal/(radius*math.cos(half))
        pixels = height*edge
        shift_px = shift*edge
        rate = 7.2*np.abs(y)/radius**2
        sets = np.array([radius > 150, (radius > 150) & (pixels <= 76.8),
                         trial(previous[2], radius, pixels),
                         trial(previous[3], radius, pixels, shift_px[0], rate)])
        if np.any(sets[2:] & ((radius <= 150) | (pixels > 76.8))):
            raise ValueError("Protected tree simplified")
        if np.any(sets[3] & ((shift_px[0] > 2.) | (rate > math.radians(2.)))):
            raise ValueError("Visual tolerance exceeded")
        depth = dx*facing
        eligible = radius <= 350
        visible = (eligible & (np.abs(y)*focal <= depth*1280)
                   & ((z-eye)*focal <= depth*800) & ((z+height-eye)*focal >= -depth*800))
        changed = (sets != previous) & eligible if n else np.zeros_like(sets)
        step = changed.sum(axis=1)
        peak = np.maximum(peak, step)
        totals[:, 0] += step
        totals[:, 1] += (changed & visible).sum(axis=1)
        totals[:, 2] += (sets & eligible).sum(axis=1)
        totals[:, 3] += (sets & visible).sum(axis=1)
        totals[:, 4] += (visible & (rate > math.radians(2)) & sets).sum(axis=1)
        if n and n % 60 == 0:
            totals[:, 5] += step
            seen_on_turn += int((visible & ~last_visible).sum())
        max_px = np.maximum(max_px, np.max(pixels*(visible & sets), axis=1))
        mask = visible & sets[2]
        worst_shift = np.maximum(worst_shift, (shift_px*mask).max(axis=1))
        below_two += ((shift_px <= 2) & mask).sum(axis=1)
        fastest = max(fastest, float(np.max(rate*mask)))
        previous = sets
        last_visible = visible
    report = {}
    for i, name in enumerate(modes):
        changes, in_view, far, on_screen, fast, turns = map(int, totals[i])
        report[name] = dict(changes=changes, changes_in_view=in_view, max_per_tick=int(peak[i]),
                            mean_far=round(far/600, 2), mean_far_in_view=round(on_screen/600, 2),
                            max_edge_height_px=round(float(max_px[i]), 2), turn_tick_changes=turns,
                            in_view_samples_above_2_deg_s=fast)
    return dict(horizontal_fov=fov, wobble=wobble, newly_in_view_on_turns=seen_on_turn,
                peak_far_bearing_deg_s=round(math.degrees(fastest), 3),
                max_outer_shift_scale_px=worst_shift.round(2).tolist(),
                mean_in_view_far_with_shift_at_most_2px=(below_two/600).round(2).tolist(),
                **report)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("replay", type=Path)
    data = read(parser.parse_args().replay)
    origin = np.hypot(*data[1][:, :2].T)
    profile = profiles()
    print(json.dumps(dict(mesh=profile, origin_counts=np.histogram(
        origin, [0, 20, 60, 150, 350, 800])[0].tolist(),
        cases=[route(*data, profile, f, w) for f, w in ((45, 0), (65, 0), (90, 0), (110, 0), (90, 2))]),
        indent=2, allow_nan=False))
