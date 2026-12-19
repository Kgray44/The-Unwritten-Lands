"""Projected union and contact probes for TillerBent. No Unreal or image writes."""
import json
from pathlib import Path
import sys

import numpy as np

from BentStudy import _patch, check_mounts, check_profile, indices, motion, positions, require, turn
from SunStudy import SunBent, Y, signals, lower_tail, selection
import TillerBent as t


def controls(base):
    from PIL import Image
    for sky in ("Noon", "Cloud"):
        for art in ("Light", "Sun"):
            route = f"118-WildwoodWalk{art}{sky}"
            log = (base/"Evidence"/(route+".log")).read_text(errors="replace")
            require(("WILDWOOD_SUNBENT selected=1 fallback=0" in log) == (art == "Sun"), "selection")
            for frame, tag, pose in ((7, "929", "at location X=1713.854 Y=0.000 Z=1163.556"),
                                     (14, " 76", "at location X=4347.604 Y=0.000 Z=866.845"),
                                     (19, "360", "xyz=-26913.20,-18048.11,3530.00 direction=-53.791,23.025")):
                require(pose in log and
                        f'[{tag}]LogCore: Display: Tracing Screenshot "ScreenShot{frame:05d}"' in log, "hold")
                folder = base/"Tests"/("BookRoute-"+route)/"Saved/Screenshots/WindowsEditor"
                with Image.open(folder/f"ScreenShot{frame:05d}.png") as image:
                    require(image.size == (1280, 720), "size")
                    rgb = np.asarray(image, dtype=float)[:, :, :3]
                windows = {7: (95, 338, 461, 544), 14: (100, 440, 515, 561), 19: (327, 600, 10, 315)}
                x, right, y, bottom = windows[frame]
                pixels = rgb[y:bottom, x:right].reshape(-1, 3)
                brightness = pixels@Y
                print(route, frame, f"Y<45 {np.mean(brightness < 45):.2%} Y05 {np.percentile(brightness,5):.2f}")


def union(mesh, width, pitch, yaw):
    # Orthographic sample centres on a 240 cm square. Interpolate local
    # height per triangle to discard buried fragments, then union overlaps.
    # No shader, mip, colour, scene occlusion or temporal filtering.
    p = positions(mesh)
    a, b = np.radians((pitch, yaw))
    axes = np.array(((-np.sin(b), np.cos(b), 0.),
                     (-np.sin(a)*np.cos(b), -np.sin(a)*np.sin(b), np.cos(a))))
    faces = np.asarray(mesh.faces)
    projected = (p@axes.T*(width/240.) + (width-1)*.5)[faces]
    lo = np.ceil(projected.min(1)).astype(int)
    hi = np.floor(projected.max(1)).astype(int)
    span = np.maximum(0, hi-lo+1)
    counts = span.prod(axis=1)
    face = np.repeat(np.arange(len(faces)), counts)
    order = np.arange(len(face))-(np.cumsum(counts)-counts)[face]
    v, u = np.divmod(order, span[face, 0])
    xy = lo[face]+np.stack([u, v], axis=1)
    origin = projected[:, 0]
    x, y = (projected[:, 1]-origin).T
    z, w = (projected[:, 2]-origin).T
    dx, dy = (xy-origin[face]).T
    det = (x*w-y*z)[face]
    with np.errstate(divide="ignore", invalid="ignore"):
        l = (w[face]*dx-z[face]*dy)/det
        m = (x[face]*dy-y[face]*dx)/det
        n = 1.-l-m
        points = p[faces[face], 2]
        height = n*points[:, 0]+l*points[:, 1]+m*points[:, 2]
    keep = (n >= 0) & (l >= 0) & (m >= 0) & (height >= 0)
    require(np.all((xy[keep] >= 0) & (xy[keep] < width)), "coverage clipped")
    pixel = xy[:, 0]+xy[:, 1]*width
    return np.array([len(np.unique(pixel[keep])), len(np.unique(pixel[keep & (height < 12)]))])


def check(m, ref, sun, i):
    count = 19*t.SHOOTS[i]
    n = indices(m, 1.)[count-1]+1
    primary = type(m)()
    for key in ("points", "uv", "colors"):
        setattr(primary, key, getattr(m, key)[:n])
    check_mounts(ref, primary, count)
    p, v = positions(m), positions(ref)
    for fn in (np.min, np.max):
        require(np.array_equal(fn(p, 0), fn(v, 0)), "tier bounds")
    tips = indices(m, 1.)
    feet = p[indices(m, 0.)].reshape(-1, 2, 3)
    selected = [j for j in range(count) if t.daughter(*divmod(j, t.SHOOTS[i]))]
    require(len(selected) == 19*(5, 3, 2)[i] and len(tips) == count+len(selected), "lod population")
    source = feet[selected]
    axis = source.mean(axis=1, keepdims=True)
    require(np.allclose(feet[count:], .72*source+.28*axis, atol=1.e-5, rtol=0.), "unseated tiller")
    require(np.all(feet[:, :, 2] == -6.), "seat height")
    original = np.asarray(sun.colors)[indices(sun, 1.)]
    require(np.array_equal(original, np.asarray(m.colors)[tips[:count]]), "main pigment or flex")
    for j in range(n, len(p), 5):
        require(p[j, 2] < p[j+2, 2] < p[j+4, 2] and p[j+1, 2] < p[j+3, 2] < p[j+4, 2], "low fold")
        for k in range(j, j+5):
            require(abs(m.colors[k][3]-m.colors[j+4][3]*m.uv[k][1]**2) < 1.e-10, "low flex")
    require(np.all(np.isfinite(p)), "positions")
    if not i:
        a, b = [np.percentile(turn(art, positions(art)), 95) for art in (ref, m)]
        require(b < a, "rest bend")
        print(f"rest p95 turn {a:.2f} -> {b:.2f} degrees")
    print(f"L{i} blades={len(tips)} triangles={len(m.faces)} signals={signals(m).round(4)}",
          "tail", lower_tail(m).round(4))
    require(np.all(abs(signals(m)/signals(sun)-1.) < .15), "lost lighting or variation")
    require(np.all(abs(lower_tail(m)/lower_tail(sun)-1.) < .14), "darkened")
    for load, press in ((.58, False), (1.35, True)):
        turns = [[], []]
        for scale, slope in (((1., 1., 1.), 0.), ((1.43, 1.16, 1.22), .43),
                             ((.11, .35, .52), .29), ((.46, .88, .60), -.38)):
            for k in range(8):
                args = (scale, slope, k*np.pi/4., load, press)
                a, b = motion(ref, *args), motion(m, *args)
                require(np.array_equal(a[indices(ref, 1.)], b[tips[:count]]), "tip motion")
                if not i:
                    turns[0].extend(turn(ref, a))
                    turns[1].extend(turn(m, b))
        if not i:
            a, b = [np.percentile(series, 95) for series in turns]
            print("wind + pressure" if press else "wind", f"p95 turn {a:.2f} -> {b:.2f} degrees")
            require(b < a, "motion elbow")


def study():
    flags = "-unattended -RenderOffscreen -TillerBent"
    require(selection(flags) == (t, "BIOSPHERE_TILLER"), "author")
    for extra in (" -TillerBent", " -SunBent", " -DuneBent"):
        try:
            selection(flags+extra)
        except ValueError:
            continue
        raise AssertionError("ambiguous author")
    old = [_patch(i) for i in range(3)]
    new = [t.model(m, i) for i, m in enumerate(old)]
    sun = [SunBent.model(m, i) for i, m in enumerate(old)]
    require(t.describe(new) == json.loads(t.RECEIPT.read_text()), "geometry")
    for i in range(3):
        check_profile(i, len(old[i].faces), (1140, 570, 285)[i], 0, 1./(2**i), len(new[i].faces))
        check(new[i], old[i], sun[i], i)
    for pitch in (-12., -53.791):
        for width in (96, 224):
            means = np.array([[union(m, width, pitch, j*30.+7.) for j in range(12)]
                              for m in [old[0], *sun, *new]], dtype=float).mean(axis=1)
            print("projected union, lower 12 cm", pitch, width, np.round(means, 1).tolist())
            relative = means[4:]/means[4]
            print("Tiller relative to near", relative.round(3).tolist())
            require(np.all(abs(relative-1.) < .07), "tier mass")
            require(np.all(means[4:, 1] > means[1:4, 1]), "lost low cover")


if __name__ == "__main__":
    if len(sys.argv) == 2:
        controls(Path(sys.argv[1]))
    study()
