"""Compare original ShadeA captures and project the optional new growth.

Run with a BrakesStudy scratch export and the parent of Evidence and Tests.
The scratch export includes Arbor's 8716bdba Tools/Verdant/Arbor recipes
for Underspray, Juvenile, Litter and Nursery. This writes no images.
"""
import csv
from functools import lru_cache
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

from ValeVisibility import coverage
import Vale
import Copse

WORLD = ("Wildwood", "Corrie", "Ridge")
PINS = ("e4e574ee6f7d4059", "f51e83a9ee56e2fc", "db42e83bf294250c")


def read(root, mode, world):
    with (root/mode/(world+"Brakes.csv")).open() as stream:
        return list(csv.DictReader(stream))


def compare(root, world):
    rows = read(root, "precise", world)
    fast = read(root, "fast", world)
    assert len(rows) == len(fast)
    errors = dict.fromkeys(("z", "east", "north", "moisture", "duff", "shade", "sun", "soil"), 0.)
    for a, b in zip(rows, fast):
        for key, value in a.items():
            if key in errors:
                errors[key] = max(errors[key], abs(float(value)-float(b[key])))
            else:
                assert b[key] == value, (world, key, a, b)
    print(world, "max absolute differences", errors)
    assert max(errors[key] for key in ("z", "east", "north")) < 1.e-12
    # Terrain diagnostics include float fields. The proposal, fit status,
    # slot and XY comparison above remains exact.
    assert max(errors.values()) < 1.e-6
    return [r for r in rows if r["fit"] == "accepted"]


def controls(base, world, pin):
    def route(kind):
        return "118-"+world+"Walk"+kind+"A"

    def log(kind):
        return (base/"Evidence"/(route(kind)+".log")).read_text(errors="replace")

    def shot(kind, number):
        path = base/"Tests"/("BookRoute-"+route(kind))/"Saved/Screenshots/WindowsEditor"
        with Image.open(path/f"ScreenShot{number:05}.png") as image:
            assert image.size == (1280, 720)
            return np.asarray(image, dtype=int)[:, :, :3]

    def poses(text):
        result = {}
        eye = None
        for line in text.splitlines():
            if "REGION_EYE" in line:
                eye = re.search(r"detached=1 xyz=(\S+) direction=(\S+) fov=83.000", line)
            elif eye and 'Tracing Screenshot "ScreenShot' in line:
                index = int(line.split('Tracing Screenshot "ScreenShot')[1][:5])
                result[index] = eye.groups()
        return result

    old, new = log("Survey"), log("Shade")
    assert "WILDWOOD_DRIFTS" not in old and re.search(r"WILDWOOD_DRIFTS .*ids="+pin, new)
    before, after = poses(old), poses(new)
    assert before[21] == before[22] == after[21] == after[22]
    assert after[39] == after[40] and after[41] == after[42]
    change = []
    for frame in (21, 22):
        a, b = (shot(kind, frame) for kind in ("Survey", "Shade"))
        change.append(np.abs(a-b).max(axis=2) > 24)
    band = (change[0] & change[1])[255:500]
    print(world, "changed in both holds, y255..499", int(band.sum()), "/", band.size)
    for index in (21, 39, 41):
        xyz, angles = after[index]
        yield index, np.fromstring(xyz, sep=",")*.01, np.radians(np.fromstring(angles, sep=","))


@lru_cache(maxsize=16)
def mesh(code, tier):
    import Underspray
    recipe, name = {441:(Underspray, "CandleFir"), 521:(Copse, "Bluehill"),
                    503:(Vale, "CopperCurl"), 504:(Vale, "ForkedFan")}[code]
    return recipe.model(name, tier)


def visibility(world, rows, frame, eye, angles):
    pitch, yaw = angles
    forward = np.array([np.cos(pitch)*np.cos(yaw), np.cos(pitch)*np.sin(yaw), np.sin(pitch)])
    side = np.array([-np.sin(yaw), np.cos(yaw), 0.])
    camera = np.array([side, np.cross(side, forward), forward])
    lens = 640./np.tan(np.radians(41.5))
    tiers = (0, 1, 2, 3) if frame == 21 else (0,)
    areas = np.zeros((len(tiers), 2))
    near = 0
    for r in rows:
        origin = np.array([float(r[k]) for k in ("x", "y", "z")])
        d = origin-eye
        if frame == 21:
            if r["stand"] != "0":
                continue
        elif np.linalg.norm(d) > 3.:
            continue
        code = int(r["code"])
        turn = np.radians(float(r["yaw"]))
        up = np.array([-float(r["east"]), -float(r["north"]), 1.])
        up /= np.linalg.norm(up)
        right = np.cross(up, [np.cos(turn), np.sin(turn), 0.])
        right /= np.linalg.norm(right)
        pose = np.array([np.cross(right, up), right, up])*.01*float(r["scale"])
        for tier in tiers:
            art = mesh(code, tier)
            points = (np.asarray(art.points) @ pose + d) @ camera.T
            # Test the four homogeneous frustum sides before division.
            # A plant straddling the eye plane can be entirely offscreen.
            uv_limit = points[:, 2:3]*[640./lens, 360./lens]
            if any(np.any(np.all(sign*points[:, :2] > uv_limit, axis=0)) for sign in (-1, 1)):
                continue
            if points[:, 2].min() < .05:
                near += int(points[:, 2].max() > .05)
                continue
            uv = points[:, :2]*(lens/points[:, 2:3])+[640., 360.]
            if (uv.max(axis=0) < 0.).any() or (uv.min(axis=0) > [1280., 720.]).any():
                continue
            xy = np.column_stack([uv, 1./points[:, 2]])
            tags = np.unique(np.asarray(art.uv1)[:, 0].astype(int))
            hit = coverage({}, art, eye, projection=lambda *_: xy, tissue=tags, sub=2)
            if hit:
                areas[tier, int(code in (441, 521))] += hit[0]
    print(world, frame, "sum of projected plant areas by tier, fern/woody",
          areas.round(1).tolist(), "near-plane crossings omitted", near)
    if frame == 21 and world == "Wildwood":
        assert np.all(areas > 0.)


if __name__ == "__main__":
    scratch, evidence = map(Path, sys.argv[1:])
    sys.path.insert(0, str(scratch/"Tools/Verdant/Arbor"))
    for island, old_id in zip(WORLD, PINS):
        accepted = compare(scratch, island)
        for hold in controls(evidence, island, old_id):
            visibility(island, accepted, *hold)
