"""Four original woody understory forms. Centimetres, ground at zero.
All tiers share cane forks, leaf nodes and fruit attachments. No placement.
"""
from dataclasses import dataclass
from math import cos, sin, tau
from Vale import MATERIAL, ROOT
from ValeGeometry import (Mesh, UP, GOLD, LEAF, FERTILE, add, along, frame,
                          mix, mul, noise, ray, right, shaft, strip, unit, bead)

SIZES = [1., .18, .073, .026]


@dataclass(frozen=True)
class Habit:
    code: int
    habitat: str
    canes: int
    height: float
    reach: float
    arch: float
    length: float
    half: float
    bark: tuple
    green: tuple
    flush: tuple
    stem_class: int = 1


HABITS = {
    "Bluehill": Habit(521, "sunlit conifer shoulder", 7, 47., 31., .13, 4.8, 1.52,
                      (.156, .067, .031), (.047, .135, .063), (.23, .157, .044)),
    "Garnet": Habit(522, "moist deciduous edge", 6, 72., 39., .29, 7.7, 3.84,
                    (.106, .062, .031), (.065, .163, .034), (.172, .231, .045)),
    "Greywand": Habit(523, "light well on damp mineral soil", 5, 91., 29., .085, 10., 1.42,
                      (.133, .104, .054), (.067, .147, .084), (.195, .284, .137)),
    "HazelFan": Habit(524, "sheltered woodland seam", 5, 108., 46., .134, 11.8, 4.6,
                      (.097, .060, .034), (.051, .116, .025), (.122, .207, .042))
}


def path(name):
    return ROOT+"/SM_Copse_"+name


def blade(m, h, p, a, key, age, hinge):
    # A petiole and an embossed midrib in one continuous strip. Size,
    # folded edges and position on the shoot describe the leaf cohort.
    def r(channel):
        return noise(h.code, key, channel)
    length = h.length*(.74+.47*r(1))*(1.-.26*age)
    width = h.half*(length/h.length)*[1., 1.04, 1.11, 1.23][m.lod]
    tint = mix(h.green, h.flush, age**4*(.4+.6*r(2)))
    if h.code == 521 and r(8) < .09:
        tint = mix(tint, (.254, .043, .021), .62)
    tint = mul(tint, .7+.54*r(3))
    lift = -.51+.69*r(4)+.94*age**3
    turn = .24*(r(5)-.5)
    steps = (9, 5, 3, 2)[m.lod]
    line, breadth, flex = [], [], []
    for k in range(steps+1):
        t = k/steps
        u = max(0., (t-.12)/.88)
        line.append(add(p, ray(a+turn*t, length*t, length*t*(lift+.62*(1.-t)))))
        if h.code == 522:
            # Three lobes and two basal shoulders in the near tier.
            envelope = (.022, .027, .55, .94, .63, 1., .49, .45, .23, 0.)[k] if m.lod == 0 else (
                sin(t*tau/2)**.64*(1.20-.48*t))
        else:
            envelope = sin(u*tau/2)**(.6 if h.code != 523 else .94)
            if h.code == 524:
                envelope *= (1.26-.56*t)*(.88 if k % 2 and not m.lod else 1.)
        breadth.append(0. if k == steps else max(.044, width*envelope))
        flex.append(hinge+(1.-hinge)*t*.33)
    strip(m, line, breadth, right(a), tint, flex, LEAF, (2, 2, 1, 1)[m.lod],
          keel=.14+.19*r(6), twist=.87*(r(7)-.5), rim=.052 if not m.lod else 0., fleck=.05)


def berry(m, p, axis, radius, pigment, hinge):
    # Pendent oblate bodies. Keep the attachment pole at the pedicel end.
    if m.lod:
        bead(m, p, mul(axis, 1.88*radius), radius, pigment, hinge, FERTILE, 5)
        return
    x, y = frame(axis)
    last = None
    for k in range(5):
        t = k*.25
        c, s = cos(t*tau/2), sin(t*tau/2)
        mid = along(p, axis, .94*radius*(1.-c))
        rgb = mul(pigment, (1.17, 1., .91, .71, .28)[k])
        if k in (0, 4):
            row = [m.vertex(mid, mul(axis, -c), rgb, hinge, .5, t, FERTILE)]
        else:
            row = []
            for j in range(8):
                a = tau*(j % 7)/7.
                d = add(mul(x, cos(a)), mul(y, sin(a)))
                n = along(mul(d, s), axis, -c)
                row.append(m.vertex(along(mid, d, radius*s), n, rgb, hinge, j/7., t, FERTILE))
        if last:
            m.join(last, row)
        last = row
    scar = along(p, axis, 1.82*radius)
    bead(m, scar, mul(axis, radius*.24), radius*.29, (.052, .022, .011), hinge, FERTILE, 4)


def raceme(m, h, p, a, key, hinge):
    blue = h.code == 521
    positions = [p]
    count = 4 if blue else 6
    for j in range(count):
        q = add(p, ray(a+.086*j, 1.17+.2*j, -1.15-(.68 if blue else 1.42)*j))
        positions.append(q)
        turn = a+j*GOLD
        axis = unit(ray(turn, 1., -.84-.35*noise(h.code, key, j)))
        seat = along(q, axis, .73 if blue else .62)
        m.marker("raceme", seat, hinge)
        if m.lod >= 2:
            continue
        shaft(m, [q, seat], .048, h.flush, [hinge]*2, .77, 3)
        ripe = (.051, .081, .171) if blue else (.415, .016, .008)
        pigment = mix(ripe, (.208, .166, .057), noise(h.code, key, 20+j)**6*.75)
        berry(m, seat, axis, .53+.21*noise(h.code, key, 40+j), pigment, hinge)
    if m.lod < 2:
        shaft(m, positions, .078, h.flush, [hinge]*len(positions), .48, 3)


def spray(m, h, fork, a, key, top, hinge, fruit):
    size = (.7+.46*noise(h.code, key, 12))*(.96 if top else 1.)
    reach = h.length*size*(.91 if top else 1.65)
    rise = h.height*size*(.17 if top else .101)
    knots = 6 if h.code in (521, 523) else 5
    line, weights = [fork], [hinge]
    for j in range(knots):
        t = (j+1.)/knots
        q = add(fork, ray(a+.32*(t-.5), reach*t, rise*t*(1.+.52*(1.-t))))
        w = hinge+(1.-hinge)*t*.61
        line.append(q)
        weights.append(w)
        m.marker("shoot", q, w)
        if j == 1 and fruit:
            raceme(m, h, q, a-.8, key, w)
        if m.lod == 3 and j < knots-2 or m.lod == 2 and j == 0:
            continue
        turn = a+(-1 if j % 2 else 1)*(1.68-.98*t+.57*noise(h.code, key, j))
        blade(m, h, q, turn, key*11+j, t, w)
    # Distant shoots retain the actual terminal nodes and joint.
    if m.lod == 3:
        line, weights = [fork, *line[-2:]], [hinge, *weights[-2:]]
    shaft(m, line, .128 if h.code == 521 else .178, mix(h.bark, h.flush, .23),
          weights, .35, 4 if not m.lod else 3)


def model(name, lod):
    if type(lod) is not int or not 0 <= lod < 4:
        raise ValueError("tier")
    h, m = HABITS[name], Mesh(lod)
    for i in range(h.canes):
        def r(channel):
            return noise(h.code*1889, i, channel)
        a = GOLD*i+.8*r(1)
        # Young upright leaders grow between long arching older canes.
        young = i % 4 == 1
        low = i in (0, 3)
        height = h.height*(.58+.42*r(2))*(1.09 if young else .61 if low else .89)
        reach = h.reach*(.63+.55*r(3))*(.46 if young else 1.28 if low else 1.)
        base = ray(a, 1.+1.4*r(4))
        line, weights = [add(base, (0., 0., -8.))], [0.]
        for j in range(7):
            t = j/6.
            q = add(base, ray(a+(r(17)-.5)*1.26*(t-.5), reach*t**(1.57 if young else .88 if low else 1.13), 4.+height*t*(1.+4.*h.arch*(1.-t))))
            q = along(q, right(a), (r(5)-.5)*reach*.5*sin(t*3.7))
            w = .67*t**1.48
            m.marker("cane", q, w)
            line.append(q)
            weights.append(w)
            if j >= 3 or j == 2 and (not young or h.code == 523):
                turn = a+(1 if j % 2 else -1)*(1.42 if j < 6 else .3)+r(6+j)-.5
                fruit = h.code in (521, 522) and not young and (j == 4 or j == 5 and r(14) < .55)
                spray(m, h, q, turn, 8*i+j, j == 6, w, fruit)
        if low or i == 2 and h.code in (523, 524):
            # A younger, bending side leader occupies the light under the older fork.
            origin = line[2]
            b = a+(.92 if i else -1.22)
            joints = [add(origin, ray(b+.28*t, h.reach*.69*t, h.height*.31*t*(1.56-.56*t)))
                      for t in (0., .46, 1.)]
            locks = [weights[2], .23, .45]
            shaft(m, joints, .34, h.bark, locks, .29, (5, 4, 3, 3)[lod])
            for k in (1, 2):
                spray(m, h, joints[k], b+(1.24 if k == 1 else -.42), 80+3*i+k, k == 2, locks[k], False)
        shaft(m, line, (.46 if young else .67)*(.72+.4*r(14)), h.bark, weights, .16)
    return m
