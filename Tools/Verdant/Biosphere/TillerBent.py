"""A second flush of low, spreading shoots inside each seated grass crown.

One continuous arc per blade. Primary tips, contact edges and flex remain
the ones from Marram. Tiller heels occupy subsets of the same edges.
"""
from math import cos, sin, hypot, sqrt
from pathlib import Path

import DuneBent as bent
from ValeGeometry import add, along, cross, mix, mul, noise, sub, unit

PATH = "/Game/UnwrittenLands/Verdant/Biosphere/SM_TillerBent"
RECEIPT = Path(__file__).with_suffix(".json")
SHOOTS = 12, 6, 3
SEED = 19832


def daughter(crown, slot):
    # Nested subsets across the three tiers. Alternate the strong side of
    # the crown, with two children in the inner three stems, then one and two.
    if slot < 3:
        return slot != int(noise(SEED, crown, 0)*3)
    if slot < 6:
        return slot == 3+int(noise(SEED, crown, 1)*3)
    return (slot+int(noise(SEED, crown, 2)*3)) % 3 == 0


def blade(out, level, key, left, right, end, width, rgb, low):
    foot = mix(left, right, .5)
    chord = sub(end, foot)
    reach, rise = hypot(*chord[:2]), chord[2]
    heading = chord[0]/reach, chord[1]/reach, 0.
    across = -heading[1], heading[0], 0.
    rand = lambda k: noise(SEED+int(low), key, k)
    if low:
        # Tighter, paler shoots lean diagonally across the old fan. Use a
        # fraction of the original heel, inset even at the finest tier.
        angle = (.55+.43*rand(3))*(-1 if rand(4)<.5 else 1)
        heading = add(mul(heading, cos(angle)), mul(across, sin(angle)))
        across = -heading[1], heading[0], 0.
        reach = min(14., reach*(.79+.33*rand(5)))
        rise = max(14., rise*(.43+.29*rand(6)))
        end = along(foot, heading, reach)
        end = end[0], end[1], rise-6.
        chord = sub(end, foot)
        left, right = mix(foot, left, .72), mix(foot, right, .72)

    # The second bend axis gives curling silhouettes even looking down
    # the long axis. Ease older tips outward, keep a tighter centre.
    curvature = (.17+.18*rand(7)) if low else .26+.31*rand(7)
    bow = add(mul(heading, -min(.97*reach, rise*curvature)),
              (0., 0., min(.77*rise, reach*curvature)))
    curl = (.13+.27*rand(8))*(1. if rand(9)>.5 else -1.)
    bow = along(bow, across, curl*min(rise, 32.)*(.59 if low else 1.))
    twist = (rand(10)-.5)*1.05
    if low:
        rows = ((0., 0.), (.47, (.89, 1.73, 3.10)[level]))
    elif level:
        rows = ((0., 0.), (.48, (2.10, 3.83)[level-1]))
    elif curvature > .42:
        rows = ((0., 0.), (.30, 1.12), (.58, .89), (.83, .37))
    else:
        rows = ((0., 0.), (.40, 1.11), (.76, .54))

    # Retain the SunBent material response on the face and on the old tips.
    base = mul(rgb, 1./1.28)
    age = .64*noise(4051, key//12, 1)+.36*noise(4051, key, 2)
    tone = mix((.95, 1.01, 1.12), (1.05, 1., .98), age)
    if low:
        tone = mix(tone, (1.02, 1.09, 1.04), .72)
    last = None
    for t, span in (*rows, (1., 0.)):
        center = along(mix(foot, end, t), bow, t*(1.-t))
        tangent = unit(along(chord, bow, 1.-2.*t))
        face = unit(cross(tangent, across))
        axis = unit(along(cross(face, tangent), face, twist*t))
        front = cross(tangent, axis)
        current = len(out.points)
        for side in ((-1, 1) if t < 1. else (0,)):
            p = along(center, axis, width*span*side)
            if t == 0.:
                p = left if side < 0 else right
            if t == 1.:
                p = end
            nx, ny, nz = unit(along(front, axis, .24*side))
            facing = unit((nx, ny, 0.))
            sky = .49+.045*t+.08*(nz-.39)
            shade = (.57, .57, .68)[level]+.65*t
            color = tone
            if t == 1.:
                sky = (.93, .75, .61)[level]
                shade = 1.04+.10*noise(4051, key, 3)
            elif t == 0. and base[0] < base[1] and level < 2:
                color = mix(tone, (1.22, .91, .90), .54)
            normal = along((0., 0., sky), facing, sqrt(1.-sky*sky))
            pigment = tuple(c*a*shade*(1.+side*.0425) for c, a in zip(base, color))
            out.vertex(p, normal, pigment, rgb[3]*t*t, (.5+.5*side, t))
        if last is not None:
            out.faces.append((last, last+1, current))
            if t < 1.:
                out.faces.append((last+1, current+1, current))
        last = current


def model(stock, level):
    count, stride = SHOOTS[level], (7, 5, 3)[level]
    bent.require(len(stock.points) == 19*count*stride, "Marram layout")
    out = type(stock)()
    for low in (False, True):
        for index in range(19*count):
            group, slot = divmod(index, count)
            if low and not daughter(group, slot):
                continue
            i = index*stride
            left, right = stock.points[i:i+2]
            width = .5*hypot(*sub(left, right))/(.38, 1., 2.7)[level]
            blade(out, level, 12*group+slot, left, right, stock.points[i+stride-1],
                  width, stock.colors[i+stride-1], low)
    return out


def describe(levels):
    data = bent.describe(levels)
    data["path"] = PATH
    return data
