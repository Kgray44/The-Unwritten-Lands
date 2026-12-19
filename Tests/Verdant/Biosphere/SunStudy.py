"""Check stored Light/Bent holds separately from offline SunBent controls.

Run python -B SunStudy.py [local directory containing Evidence and Tests].
No generated images and no rendering or placement calls.
"""
import json
from pathlib import Path
import re
import sys

import numpy as np

from BentStudy import _patch, bent, check_mounts, indices, motion, positions, require
from DuneBentAuthor import selection
import SunBent

Y = np.array((.2126, .7152, .0722))


def holds(base):
    from PIL import Image

    def log(name):
        return (base/"Evidence"/f"118-WildwoodWalk{name}.log").read_text(errors="replace")

    def mounts(name, display):
        rows = re.findall(r"WILDWOOD_GRASS tile=([-,0-9]+) base=(\w+) display=(\w+) "
                          r"lod=([.0-9]+) installed=(\d+) n=(\d+) poses=(\w+)", log(name))
        require(len(rows) == len({r[0] for r in rows}) == 89, "stride tile coverage")
        require(all(r[1:5] == ("SM_Marram", display, "0.70", "1") for r in rows), "mounts")
        return {r[0]: r[5:] for r in rows}

    # Installed matrices are available from the separate Stride controls.
    a = mounts("StrideWildwoodGrassA", "SM_Marram")
    require(a == mounts("StrideWildwoodBentA", "SM_DuneBent"), "mount signature")
    print("Stride matching transforms", len(a), "tiles", sum(int(v[0]) for v in a.values()), "patches")

    windows = {14: [(100, 440, 515, 561), (1180, 1270, 448, 498)],
               19: [(327, 600, 10, 315), (1, 245, 559, 719), (816, 1080, 210, 440)]}
    for sky in ("Noon", "Cloud"):
        for name in ("Light"+sky, "Bent"+sky):
            text = log(name)
            require("[ 76]LogCore: Display: Tracing Screenshot \"ScreenShot00014\"" in text and
                    "at location X=4347.604 Y=0.000 Z=866.845" in text and
                    "[360]LogCore: Display: Tracing Screenshot \"ScreenShot00019\"" in text and
                    "xyz=-26913.20,-18048.11,3530.00 direction=-53.791,23.025" in text,
                    "walk or Grove mismatch")
            require(("WILDWOOD_DUNEBENT selected=1 fallback=0" in text) == name.startswith("Bent"),
                    "wrong trial")
            for n, samples in windows.items():
                folder = base/"Tests"/f"BookRoute-118-WildwoodWalk{name}"/"Saved/Screenshots/WindowsEditor"
                with Image.open(folder/f"ScreenShot{n:05d}.png") as image:
                    require(image.size == (1280, 720), "resolution")
                    frame = np.asarray(image, dtype=float)[:, :, :3]
                for x, right, y, bottom in samples:
                    patch = frame[y:bottom, x:right].reshape(-1, 3)
                    value = patch@Y
                    print(f"{name} {n} x{x} Y<45 {100*np.mean(value<45):.3f}% "
                          f"Y05 {np.percentile(value,5):.2f} RGB span {np.ptp(patch,axis=1).mean():.2f}")


def signals(mesh, rgb=None, normal=None):
    # Linear vertex pigments, area-weighted per face. Sky term is a single
    # overhead cosine probe for diagnosis, not predicted UE pixel values.
    v = positions(mesh)[np.array(mesh.faces)]
    area = np.linalg.norm(np.cross(v[:, 1]-v[:, 0], v[:, 2]-v[:, 0]), axis=1)
    weight = np.bincount(np.ravel(mesh.faces), np.repeat(area/3., 3))
    weight /= weight.sum()
    color = np.array((rgb or mesh).colors)[:, :3]
    nz = np.array((normal or mesh).normals)[:, 2]
    lum = color@Y
    return np.array([weight@lum, weight@(lum*nz), weight@nz,
                     weight@np.ptp(color, axis=1), np.sqrt(weight@(lum-weight@lum)**2)])


def lower_tail(m):
    # A shallow walk angle and the recorded Grove pitch. Integrate twelve
    # azimuths on a flat patch. No light transport, atmosphere or tone mapping.
    faces = np.array(m.faces)
    v = positions(m)[faces]
    cross = np.cross(v[:, 1]-v[:, 0], v[:, 2]-v[:, 0])
    lum = np.array(m.colors)[faces, :3].mean(axis=1)@Y
    cosine = np.array(m.normals)[faces, 2].mean(axis=1)
    signal = lum*cosine
    order = np.argsort(signal)
    result = []
    for pitch in (-12., -53.791):
        a, b = np.radians(pitch), np.arange(12)*np.pi/6.
        sight = np.stack((np.cos(a)*np.cos(b), np.cos(a)*np.sin(b), np.full_like(b, np.sin(a))))
        area = np.abs(cross@sight).sum(axis=1)*(v[:, :, 2].mean(axis=1)>0.)
        cdf = np.cumsum(area[order])
        result.append(signal[order[np.searchsorted(cdf, cdf[-1]*.05)]])
    return np.array(result)


def study():
    flags = "-unattended -RenderOffscreen "
    require(selection(flags+"-SunBent")[0] is SunBent and selection(flags+"-DuneBent")[0] is bent,
            "wrong author")
    for command in (flags, flags+"-SunBent -DuneBent", "-SunBent", flags+"-SunBent -SunBent"):
        try:
            selection(command)
        except ValueError:
            continue
        raise AssertionError("unsafe selection")
    original = [_patch(i) for i in range(3)]
    dark = [bent.model(m, i) for i, m in enumerate(original)]
    trial = [SunBent.model(m, i) for i, m in enumerate(original)]
    require(SunBent.describe(trial) == json.loads(SunBent.RECEIPT.read_text()), "unreviewed buffers")
    # Stock L1 and L2 were reduced from L0 at build. Do not use the much
    # more upright normals on its two unused hand tiers as the target.
    base = signals(original[0])
    print("area means Y, Y*Nz, Nz, RGB span, Y stddev")
    print("Marram L0", base.round(4))
    for level, (old, ref, m) in enumerate(zip(original, dark, trial)):
        require(m.points == ref.points and m.faces == ref.faces and m.uv == ref.uv and
                [a[3] for a in m.colors] == [a[3] for a in ref.colors], "motion input changed")
        check_mounts(old, m, (228, 114, 57)[level])
        for scale, slope in (((1., 1., 1.), 0.), ((1.43, 1.16, 1.22), .43),
                             ((.11, .35, .52), .29), ((.46, .88, .60), -.38)):
            for k in range(8):
                for load, press in ((.58, False), (1.35, True)):
                    args = (scale, slope, k*np.pi/4., load, press)
                    require(np.array_equal(motion(ref, *args), motion(m, *args)), "wind or contact changed")
        a, b = [np.array(q.colors)[indices(q, 1.), :3] for q in (old, m)]
        require(np.array_equal(a[:, 0]>a[:, 1], b[:, 0]>b[:, 1]), "dry fan reassignment")
        ratio = (b@Y)/(a@Y)
        require(np.all((ratio > .75) & (ratio < .93)), "bleached or dark tips")
        value = signals(m)
        print(f"L{level} Dune", signals(ref).round(4), "Sun", value.round(4),
              "tip ratio", np.round([ratio.min(), ratio.max()], 3))
        tail = lower_tail(m)
        print("projected Y*Nz p05 walk / Grove, Marram L0, Dune, Sun",
              lower_tail(original[0]).round(4), lower_tail(ref).round(4), tail.round(4))
        require(np.all(abs(tail/lower_tail(original[0])-1.) < .20), "dark faces")
        print("isolated overhead terms, RGB only / normals only",
              round(signals(ref, rgb=m)[1], 4), round(signals(ref, normal=m)[1], 4))
        require(np.all(abs(value/base-1.) < .12), "tier brightness, span or variation")
    print("PASS offline SunBent. Runtime images only for the original Light and Bent pair.")


if __name__ == "__main__":
    if len(sys.argv) == 2:
        holds(Path(sys.argv[1]))
    study()
