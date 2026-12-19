"""Red spruce. Editable, deterministic authoring geometry in Unreal centimetres.

There is no world RNG or scatter here. Construct the branch skeleton once, then
sample the same joints at every resolution. UV0 is partitioned by tissue.
"""
from dataclasses import dataclass
from math import cos, sin, tau, hypot, dist
from random import Random
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Landscape"))
from Flora import Mesh, add, mul, mix, unit, cross, at, UP, ZERO


@dataclass(frozen=True)
class Habit:
    seed: int
    stage: str
    height: float
    crown_floor: float
    spread: float
    lean: float
    exposure: float
    lost_top: float
    stiffness: float


HABITS = {
    "Spire": Habit(73619, "young-adult", 1115, 176, 198, 17, .06, 0, .93),
    "Gale": Habit(34817, "mature", 985, 222, 241, 118, .48, 0, .76),
    "Break": Habit(20249, "mature-damaged", 1060, 291, 231, 45, .17, .20, .82),
}
SIZES = [1., .46, .16, .059]
ROOT = "/Game/UnwrittenLands/Verdant/Arbor/"
BARK = (.132, .086, .060)
TWIG = (.159, .077, .033)
SILVER = (.225, .185, .141)
SPRUCE = (.048, .120, .047)
# x/y/z extent reserved on each side for the material's capped displacement.
PADDING = (35., 35., 8.)


def along(curve, t):
    k = t * (len(curve) - 1)
    i = min(int(k), len(curve) - 2)
    return mix(curve[i], curve[i+1], k-i)


def trunk(h, z):
    # Within the established collision shaft, then bow to leeward.
    u = max(0., (z-430.)/(h.height-430.))
    return (4+1.45*sin(z*.017+h.seed)+h.lean*u*u,
            -2+1.1*cos(z*.022)+u*(19*sin(5*u+h.seed)-11), z)


@dataclass(frozen=True)
class Limb:
    path: tuple
    angle: float
    length: float
    seed: int
    light: float
    dead: bool


def skeleton(h):
    rng = Random(h.seed)
    top = h.height*(1-h.lost_top)
    for whorl in range(21):
        z = 93 + whorl*(h.height-136)/20 + rng.uniform(-11, 11)
        count = rng.randint(4, 7)
        az = whorl*2.39996 + rng.uniform(-.35, .35)
        for j in range(count):
            seed = h.seed*256+whorl*8+j
            r = Random(seed).uniform
            height = z + r(-19, 19)
            if height > top-14:
                continue
            a = az + tau*j/count + r(-.25, .25)
            u = max(0., (height-h.crown_floor)/(h.height-h.crown_floor))
            # Storm loss on exposed side. Retain bare hangers and stubs.
            load = h.exposure*cos(a)
            dead = height < h.crown_floor or r(0, 1) < .043 - min(load, 0)*.48
            reach = (13+h.spread*(1-u)**.79)*r(.68, 1.15)*(1+load)
            if dead:
                reach *= r(.12, .51)
            pitch = r(-.54, -.08) if dead else r(-.34, -.06)+.55*u**1.7
            bow, sag = r(-.24, .24), r(.045, .17)
            path = tuple(at(trunk(h, height), a+bow*t, reach*t,
                            reach*(pitch*t - sag*4*t*(1-t) + .083*t**6))
                         for t in (0., .25, .5, .75, 1.))
            yield Limb(path, a+bow, reach, seed, u, dead)


def tube(m, path, radii, sides, color, flex, tag=2, cap=False):
    # Parallel-transport the seam. Distance gives axial bark scale, including
    # on lateral roots. U wraps at the duplicated last vertex of each ring.
    side, last, length = (1., 0., 0.), None, 0.
    for i, (center, radius, weight) in enumerate(zip(path, radii, flex, strict=True)):
        axis = unit(add(path[min(i+1, len(path)-1)], mul(path[max(0, i-1)], -1)))
        if hypot(*cross(axis, side)) < .08:
            side = (0., 1., 0.) if abs(axis[1]) < .9 else UP
        up = unit(cross(axis, side))
        side = cross(up, axis)
        if i:
            length += dist(path[i-1], center)
        ring = []
        for j in range(sides+1):
            a = tau*(j % sides)/sides
            n = add(mul(side, cos(a)), mul(up, sin(a)))
            scale, pigment = 1., 1.
            if tag == 0:
                lobe = cos(7*a+.45*sin(length*.033))
                grain = sin(13*a+length*.008+sin(5*a)) + .62*cos(23*a-length*.03)
                scale += (.036+.145*max(0., 1.-length/103))*lobe+.027*grain
                pigment += .19*lobe+.13*grain+.135*sin(a*4+length*.025)
            elif tag == 4:
                scale += .09*sin(5*a+i*2.4)
            else:
                scale += .074*sin(3*a+length*.047)
                pigment += .18*sin(a)
            q = add(center, mul(n, radius*scale))
            if tag == 0 and cap and i == len(path)-1:
                q = add(q, mul(axis, radius*(cos(9*a)+.48*sin(16*a))))
            ring.append(m.v(q, n, mul(color, pigment), weight, tag+j/sides, length*.01))
        if last:
            m.join(last, ring)
        last = ring
    if cap:
        tip = m.v(path[-1], axis, (.31, .19, .085), flex[-1], tag+.5, length*.01+.017)
        m.faces.extend((a, tip, b) for a, b in zip(last, last[1:]))


def bole(m, h, lod):
    top = h.height*(1-h.lost_top)
    zs = [-56., 0., 12., 29., 56., 99., 151., 221., 320., 430.]
    zs.extend(430+(top-430)*j/11 for j in range(1, 12))
    if lod >= 2:
        zs = zs[::2] if lod == 2 else [zs[k] for k in (0, 3, 9, 15, 20)]
    radii = [16*(1-(max(z, 0)/h.height)**1.46)+.6+12*max(0, 1-z/56)**2
             if z >= 0 else 31. for z in zs]
    tube(m, [trunk(h, z) for z in zs], radii, (48, 19, 10, 6)[lod],
         BARK, [0.]*len(zs), 0, cap=bool(h.lost_top))
    if lod == 3:
        return
    r = Random(h.seed+127).uniform
    for i in range(7):
        a = i*tau/7+r(-.18, .18)
        length = r(68., 114.)
        path = [trunk(h, r(26., 48.)), at(ZERO, a, 22, 17),
                at(ZERO, a+.08, 34, 6), at(ZERO, a-.07, length*.61, r(-3., 4.)),
                at(ZERO, a+.13, length*.82, -12), at(ZERO, a+.12, length, -length*.68)]
        tube(m, path, (10, 12, 9, 6, 4, .8), (13, 7, 4)[lod], BARK, [0.]*6)
        if not lod:
            for sign in (-1, 1):
                p = path[2 if sign < 0 else 3]
                tube(m, [p, at(p, a+sign*.89, 17, -4), at(p, a+sign*.65, 34, -42)],
                     (4.5, 3, .7), 6, BARK, [0.]*3)


def fan(m, p, q, width, roll, tint, hinge, end, lod, far=False, elbow=None):
    # A folded spray, with a shared stem and softly rounded shading normals.
    d = unit(add(q, mul(p, -1)))
    side = unit(cross(UP, d))
    up = cross(d, side)
    right = add(mul(side, cos(roll)), mul(up, sin(roll)))
    normal = cross(d, right)
    last = None
    rows = (((0., .09), (.23, .85), (.5, 1.), (.8, .62), (1., .06)),
            ((0., .09), (.34, 1.), (.72, .8), (1., .06)),
            ((0., .12), (.46, 1.), (1., .11)))[min(lod, 2)]
    for t, span in rows:
        # Keep the keel on the wood. Twist comes from the folded margins.
        center = mix(p, q, t)
        if elbow is not None and 0. < t < 1.:
            center = elbow
        row = []
        sides = (-1, 0, 1) if lod == 0 else (-1, 1)
        if lod and t in (0., 1.):
            sides = (0,)
        for k in sides:
            v = add(center, mul(right, k*width*span))
            v = add(v, mul(normal, -.37*abs(k)*width*span if lod == 0 else 0.))
            n = add(add(normal, mul(right, k*.53)), mul(UP, .55))
            shade = mul(tint, .63+.55*t+.08*k)
            row.append(m.v(v, n, shade, hinge+(end-hinge)*t, (8.5 if far else 6.5)+.5*k, t))
        if last and len(last) == 1:
            m.faces.append((last[0], row[1], row[0]))
        elif last and len(row) == 1:
            m.faces.append((last[0], last[1], row[0]))
        elif last:
            for a, b, c, e in zip(last, last[1:], row, row[1:]):
                m.faces.extend(((a,b,c), (b,e,c)))
        last = row


def brush(m, p, q, flex0, flex1, color, seed):
    # Individual pointed needles on the low terminal shoots within reach.
    d = unit(add(q, mul(p, -1)))
    side = unit(cross(UP, d))
    normal = cross(d, side)
    r = Random(seed).uniform
    for i in range(39):
        t = .63+.36*i/39
        a = 2.39996*i + r(-.19, .19)
        root = mix(p, q, t)
        radial = add(mul(side, cos(a)), mul(normal, sin(a)))
        delta = mul(unit(add(radial, mul(d, r(.36, 1.15)))), r(1., 1.6))
        right = mul(unit(cross(delta, radial)), .082)
        weight = flex0+(flex1-flex0)*t
        ids = [m.v(add(root, mul(right, sign)), radial, color, weight, 10.5+sign*.5, 0.)
               for sign in (-1, 1)]
        end = m.v(add(root, delta), radial, mul(color, 1.52), weight+.01, 10.5, 1.)
        # UE front faces wind clockwise when viewed from the outward radial
        # normal. Leave positions, hinge weights and pigments unchanged.
        m.faces.append((ids[1], ids[0], end))


def shoots(m, limb, lod):
    r = Random(limb.seed+0x3123).uniform
    path, a, span = limb.path, limb.angle, limb.length
    count = 2*int(3 + span/37)
    tint = mul(SPRUCE, r(.77, 1.21)*(.83+.34*limb.light))
    if lod == 3:
        for sign in (-1, 1):
            q = at(path[-1], a+.64*sign, span*.19, span*.02)
            elbow = at(path[2], a+sign*1.35, span*.11, -span*.06)
            fan(m, path[0], q, span*.26, .61*sign, tint, 0., .78, 2, True, elbow)
        return
    for i in range(count+1):
        terminal = i == count
        t = 1. if terminal else .13+.79*(i+r(.05, .91))/count
        p = along(path, t)
        rot = a if terminal else a+(-1 if i%2 else 1)*r(.65, 1.37)
        length = span*r(.17, .28) if terminal else span*r(.29, .57)*(1-.48*t)
        lift = length*(r(-.04, .45) if terminal else r(-.72, .06)+.29*limb.light)
        q = at(p, rot, length, lift)
        roll = r(-1.12, 1.12)
        hue = mul(tint, r(.76, 1.21))
        hinge = .48*t
        bend = hinge + .27
        if lod == 2 and not terminal and i % 4 >= 2:
            continue
        width = min(24., length*.34)
        fan(m, p, q, width*(1., 1.13, 1.76)[lod], roll, hue, hinge, bend, lod, lod==2)
        if lod == 0:
            tube(m, [p, q], (.63, .12), 3, TWIG, (hinge, bend))
            if length > 21 and i%2 == 0:
                # A second plane of younger growth so a side view has depth.
                tip = at(q, rot+.52, 4., 5.)
                fan(m, mix(p, q, .41), tip, width*.58, roll+1.44,
                    mul(hue, 1.1), hinge+.41*.27, bend+.08, 1)
            if 78 < q[2] < 270 and length > 21 and (terminal or i%4 == 1):
                brush(m, p, q, hinge, bend, hue, limb.seed+i)
            if limb.light > .52 and i == 1 and limb.seed%3 == 0:
                anchor = mix(p, q, .68)
                tube(m, [at(anchor, 0, 0, -z) for z in (0., .6, 1.7, 3., 3.8)],
                     (.19, .84, 1.08, .78, .12), 7, TWIG, [hinge+.68*.27]*5, 4, True)


def model(name, lod):
    if lod not in range(len(SIZES)):
        raise ValueError("Invalid red spruce detail level")
    h = HABITS[name]
    m = Mesh()
    bole(m, h, lod)
    for limb in skeleton(h):
        if lod == 3 and limb.dead:
            continue
        if lod == 2:
            # Low-cost two-sided wood at distance. Preserve all five hinge
            # positions, without the full circumference of secondary stems.
            m.bough(limb.path, 1.65+limb.length*.012, SILVER if limb.dead else BARK, .48)
        elif lod < 2:
            radius = 1.23+limb.length*.012
            tube(m, limb.path, [radius*x for x in (1., .73, .46, .27, .12)],
                 (7, 3)[lod], SILVER if limb.dead else BARK,
                 [0., .12, .24, .36, .48], cap=limb.dead)
        if not limb.dead:
            shoots(m, limb, lod)
        elif lod == 0 and limb.length > 37.:
            p = limb.path[2]
            tube(m, [p, at(p, limb.angle+.93, 18, 5), at(p, limb.angle+1.4, 26, 0)],
                 (1.1, .58, .22), 4, SILVER, (.24, .32, .43), cap=True)
    return m
