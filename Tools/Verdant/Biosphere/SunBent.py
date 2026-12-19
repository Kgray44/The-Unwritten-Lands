"""Relight DuneBent using the original crown palette and folded blade normals.

No changes to the three meshes' positions, topology, motion inputs or UVs.
"""
import json
from math import sqrt
from pathlib import Path

import DuneBent as bent
from ValeGeometry import mix, mul, noise, unit

PATH = "/Game/UnwrittenLands/Verdant/Biosphere/SM_SunBent"
RECEIPT = Path(__file__).with_suffix(".json")


def model(stock, level):
    m = bent.model(stock, level)
    reference = json.loads(bent.RECEIPT.read_text(encoding="utf-8"))
    bent.require(bent.inspect(m) == reference["geometrySha256"][level], "unreviewed DuneBent")
    stock_ends = [i for i, (_, t) in enumerate(stock.uv) if t == 1.]
    ends = [i for i, (_, t) in enumerate(m.uv) if t == 1.]
    shoots = (12, 6, 3)[level]
    bent.require(len(ends) == len(stock_ends) == 19*shoots, "roster")
    start = 0
    for j, (end, parent) in enumerate(zip(ends, stock_ends)):
        crown, slot = divmod(j, shoots)
        key = 12*crown+slot
        bent.require(m.points[end] == stock.points[parent], "source correspondence")
        # Source tip holds a fixed 1.28 value gain on every tier. Recover
        # the original correlated shoot brightness within each dry/green fan.
        base = mul(stock.colors[parent], 1./1.28)
        dry = base[0] > base[1]
        age = .64*noise(4051, crown, 1)+.36*noise(4051, key, 2)
        warm = noise(4051, key, 3)
        for i in range(start, end+1):
            u, t = m.uv[i]
            # Keep the ochre sheath narrow. This field already applies age,
            # transmission and wear in the material. Roll off hot tips only.
            shade = (.57, .57, .68)[level]+.65*t
            if t == 1.:
                shade = 1.04+.10*warm
            tone = mix((.95, 1.01, 1.12), (1.05, 1., .98), age)
            if not dry and t == 0. and level < 2:
                tone = mix(tone, (1.22, .91, .90), .54)
            rgb = tuple(c*a*shade*(1.+(u-.5)*.085) for c, a in zip(base, tone))
            m.colors[i] = (*rgb, m.colors[i][3])

            # Retain twist and bevel in azimuth. Restore the sky-facing
            # normal bias of rendered Marram, which reduces from the first
            # tier. Its authored L1/L2 use a much steeper bias than L0.
            nx, ny, nz = m.normals[i]
            facing = unit((nx, ny, 0.))
            sky = .49+.045*t+.08*(nz-.39)
            if t == 1.:
                sky = (.93, .75, .61)[level]
            run = sqrt(1.-sky*sky)
            m.normals[i] = (facing[0]*run, facing[1]*run, sky)
        start = end+1
    return m


def describe(levels):
    data = bent.describe(levels)
    data["path"] = PATH
    return data
