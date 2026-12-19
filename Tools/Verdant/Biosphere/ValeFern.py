"""Woodland fern crowns. Every leaflet grows on an authored rachis."""
from math import cos, pi, sin, tau
from ValeGeometry import (ZERO, UP, PIVOT, GOLD, PINNA, FERTILE, add, sub, mul, mix, along,
                          unit, cross, ray, right, noise, shaft, stem, strip, leaf, bead)


def frond(m, habit, index, a, spread, height, tint, fertile, lifted, edge=False):
    # Noncircular arch. Older outer fronds bow down and twist out of the vase.
    lod = m.lod
    hand = 1 if index % 2 else -1
    direction = right(a)
    reed = (.082, .094, .026) if fertile else (.13, .20, .038)

    def point(t):
        reach = spread*(.34*t+.66*t*t)
        z = height*(t+lifted*sin(pi*t))
        return along(ray(a, reach, z), direction, hand*spread*.074*sin(1.61*pi*t))

    # One skeleton across quality levels. Fine and middle levels attach
    # paired pinnae directly at stalk knots. Far tiers keep a lobed edge.
    pairs = (11 if habit.style == "vase" else 8) + index % 2
    ts = [.19+.76*(j+.5)/pairs for j in range(pairs)]
    knots = [0., .12]+ts+[1.]
    profile = [point(t) for t in knots]
    m.marker("frond", profile[-1], .91)
    width = spread*(.19 if habit.style == "vase" else .27)
    if lod >= 2:
        # Fold the paired silhouette round the original tip, no flat cards.
        n = pairs*2 if lod == 2 else 10
        path = [point(.18+.82*k/n) for k in range(n+1)]
        # Keep separated lobes when the individual pinnae merge. Deep
        # notches stop the outer arch from turning into a solid paddle.
        lobe, notch = (1., .52) if lod == 2 else (1.12, .31)
        widths = [width*(.24+.76*sin(pi*(k+.7)/(n+1))**.7)*
                  (lobe if k % 2 else notch) for k in range(n)]+[0.]
        strip(m, path, widths, direction, tint, [.91*(.18+.82*k/n) for k in range(n+1)],
              FERTILE if fertile else PINNA, 2 if lod == 2 else 1, .21, hand*.42, .10)
        shaft(m, [PIVOT, ZERO, path[0]], .23, reed, [0., 0., .91*.18], .52, 3)
        return
    shaft(m, [PIVOT]+profile, .21, reed, [0.]+[.91*t for t in knots], .16, 5 if not lod else 3)
    for j, t in enumerate(ts):
        p = point(t)
        axis = unit(sub(point(t+.025), point(t-.025)))
        wing = unit(along(direction, UP, hand*.26*sin(pi*t)))
        for sign in (-1, 1):
            variation = noise(habit.seed, index*32+2*j+(sign+1)//2, 8)
            length = width*(.29+.71*sin(pi*(j+1)/pairs)**.68)*(.87+.24*variation)
            delta = along(mul(wing, sign*length), axis, (.26+.44*t)*length)
            across = mul(axis, sign)
            bow = add(mul(UP, .15*length), mul(axis, .05*length))
            # At the first transition the tines lose their pleats and
            # teeth. Flatten slightly wider about the same attachment.
            breadth = 1.19 if edge and lod == 1 else 1.
            leaf(m, p, delta, across, breadth*length*(.23 if habit.style == "vase" else .31),
                 bow, mul(tint, .81+.29*variation+.11*t), .91*t, .91*t+.06,
                 FERTILE if fertile else PINNA, 8 if not lod else 3,
                 2 if not lod else 1, -.19, sign*(.32+.39*t), .20, .6)
            # Paired spore clusters on the underside of selected inner fronds.
            if not lod and fertile and 1 < j < pairs-1:
                for k in (3, 5):
                    f = k/8
                    centre = along(along(p, delta, f), bow, 4.*f*(1.-f))
                    bead(m, centre, (0., 0., -.10), .075, (.24, .098, .021),
                         .91*t+.06*f, FERTILE, 4)
    leaf(m, profile[-2], sub(profile[-1], profile[-2]), direction, .55, mul(UP, .4),
         tint, .91*ts[-1], .91, PINNA, 4 if not lod else 2)


def fan(m, habit, index, a, spread, height, tint):
    # Dark forked stipe, two diverging branchlets and fan-shaped pinnules.
    dark = (.038, .020, .012)
    base = ray(a, spread*.26, height*.84)
    elbow = ray(a, spread*.11, height*.52)
    shaft(m, [PIVOT, ZERO, elbow, base], .125, dark, [0., 0., .32, .59], .58)
    for hand in (-1, 1):
        b = a+hand*.57
        path = [add(base, ray(b+.31*hand*t, spread*t*.76, height*(.16*t+.092*sin(pi*t))))
                for t in (0., .2, .4, .6, .8, 1.)]
        m.marker("fan", path[-1], .9)
        if m.lod == 3:
            strip(m, path, [1., 2.3, 1.8, 2.7, 2.1, 0.], right(b), tint,
                  [.59+.062*k for k in range(6)], PINNA, 1, -.13)
            continue
        shaft(m, path, .085, dark, [.59+.062*k for k in range(6)], .38, 3)
        for k, p in enumerate(path[1:], 1):
            angle = b+hand*(1.01-.14*k)+.16*sin(k+index)
            length = (3.9+.22*sin(index+k))*(.83 if k == 5 else 1.)
            f = .59+.062*k
            for lobe in range(-1, 2) if not m.lod else (0,):
                d = angle+lobe*.34
                w = length*(.21 if not m.lod else .53)
                arc = [add(p, ray(d, length*t, .69*sin(t*pi)-.4*t)) for t in (0., .44, .85, 1.)]
                strip(m, arc, [.025, w*.42, w, w*.74], right(d), mul(tint, .96+.04*lobe),
                      [f, f+.015, f+.04, f+.06], PINNA, 2 if m.lod < 2 else 1, .17, .26*hand, .12)


def fern(m, h, edge=False):
    for i in range(h.count):
        a = i*GOLD+.57*noise(h.seed, i, 1)
        low = (i+1)/h.count
        spread = h.reach*(.39+.54*low+.12*noise(h.seed, i, 2))
        height = h.height*(1.-.69*low)*(.86+.16*noise(h.seed, i, 4))
        tint = mul(h.green, .84+.3*noise(h.seed, i, 7))
        if i == h.count-1 and h.style != "fan":
            tint = mix(tint, (.27, .133, .042), .52)
        if h.style == "fan":
            fan(m, h, i, a, spread, height*1.15, tint)
        else:
            frond(m, h, i, a, spread, height, tint, i in (0, 2), .19+.46*low, edge)
    # Unfurling inner crozier, spiral tightens towards the centre.
    a = noise(h.seed, 0, 13)*tau
    q = ray(a, 1.9, .74*h.height)
    n = (22, 14, 8, 5)[m.lod]
    path = [PIVOT, ZERO, ray(a, .35, .35*h.height)]
    for k in range(n+1):
        t = k/n
        arch = 2.42*pi*t
        radius = (1.-.77*t)*1.82
        path.append(add(q, ray(a, 1.82-radius*cos(arch), radius*sin(arch))))
    m.marker("crozier", path[-1], .94)
    stem(m, path, [.24, .235, .22]+[.2-.108*k/n for k in range(n+1)],
         (.19, .27, .057), [0., 0., .35]+[.68+.26*k/n for k in range(n+1)],
         (7, 5, 3, 3)[m.lod], PINNA)
