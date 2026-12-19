"""Diagnostic only. Linear petal pigment over measured 118 background.
No native lighting, material, fog, shadows, texture filtering, motion or TAA.
"""
import csv
from pathlib import Path
import sys
import numpy as np

import ValeVisibility as screen
import Vale
import ValeEdge


def proxy(row, eye, recipe):
    results = []

    def sample(lo, mask, ink):
        # Median RGB in Windows 118 shot 14, inclusive 1000..1062, 320..375.
        srgb = np.array([141., 119., 83.])/255.
        ground = ((srgb+.055)/1.055)**2.4
        roi = np.zeros_like(mask, dtype=bool)
        x, y = lo
        roi[max(0, 320-y):max(0, 376-y), max(0, 1000-x):max(0, 1063-x)] = True
        results.append(round(float(mask[roi].sum()), 3))
        for intensity in (1., 2.):
            light = np.clip(ground*(1.-mask[..., None])+intensity*ink, 0., 1.)
            display = np.where(light <= .0031308, 12.92*light, 1.055*light**(1./2.4)-.055)
            r, g, b = np.rint(display*255.).astype(int).transpose(2, 0, 1)
            pink = (r>150) & (r-g>32) & (b>g)
            results.append((int(pink.sum()), int(pink[roi].sum())))

    data = screen.coverage(row, screen.model(row["Code"], 3, recipe), eye, sample)
    assert data and results
    return (round(data[0], 3), data[1], *results)


def compare(path):
    # Exactly one representative per class per phase, selected before
    # examining visibility. Reproducible relative eyes, no environment.
    with path.open(newline="", encoding="ascii") as file:
        rows = [{k: float(x) for k, x in r.items()} for r in csv.DictReader(file)]
    assert len(set((r["X"], r["Y"]) for r in rows)) == len(rows)
    for early in (1, 0):
        for code in (502, 506, 509):
            group = sorted((r for r in rows if r["Code"]==code and r["Early"]==early),
                           key=lambda r: (r["Size"], r["X"], r["Y"]))
            row = group[len(group)//2]
            row["Code"] = code
            x, y, z = row["X"], row["Y"], row["Z"]
            fern = code == 502
            eye = (x-4.5, y-1.8, z+1.35) if fern else (x-18., y-11.45, z+.2)
            areas = [screen.coverage(row, screen.model(code, tier, recipe), eye)
                     for recipe in (Vale.model, ValeEdge.model) for tier in ((0, 1) if fern else (3,))]
            assert all(areas)
            if fern:
                assert areas[0] == areas[2]
            print(path.stem, early, code, len(group), "%.3f %.3f" % (x, y),
                  " ".join("%.2f/%d" % result[:2] for result in areas))


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    folder = Path(sys.argv[1])
    for frame, row in screen.samples(folder/"Walk118.csv"):
        if row["Code"] in (506, 509):
            for module in (Vale, ValeEdge):
                print(frame, row["Code"], module.__name__, proxy(row, screen.EYES[frame], module.model))
    for region in ("Corries", "Shelf", "Gorge"):
        compare(folder/(region+"Edge.csv"))
