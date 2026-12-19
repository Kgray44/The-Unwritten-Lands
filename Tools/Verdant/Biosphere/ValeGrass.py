"""Tuft, panicle, grain spike and wet-margin spikelets. All geometry is static at rest."""
from math import atan2, hypot, pi, sin
from ValeGeometry import (UP, ZERO, PIVOT, GOLD, BLADE, AWN, add, sub, mul, along, mix,
                          ray, right, fade, shaft, leaf, stem, strip, bead, noise)


def panicle(m, h, top, a):
    # Branches spring at distinct heights from the intact flowering culm.
    for i, start in enumerate(top):
        w = .71+.052*i
        m.marker("panicle", start, w)
        for k in range(2 if m.lod < 2 else 1):
            b = a+i*GOLD+k*pi
            d = 4.2-.58*i
            end = add(start, ray(b, d, 2.6+.34*i))
            if m.lod >= 2:
                leaf(m, start, sub(end, start), right(b), .21, (0., 0., .39),
                     h.flower, w, w+.06, AWN, 2 if m.lod == 2 else 1, 1)
                continue
            mid = along(mix(start, end, .52), UP, .36)
            shaft(m, [start, mid, end], .036, h.flower, [w, w+.03, w+.06], .55, 3)
            for j, p in enumerate((mid, end)):
                for l in range(3 if not m.lod else 1):
                    u = b+l*2.35
                    tint = mix(h.flower, (.39, .194, .073), .43 if j else .17)
                    bead(m, p, ray(u, .59, .9), .108, tint, w+.03*(j+1), AWN, 4)


def grains(m, h, top, a):
    # Paired, two-ranked grains on the coast. The sedge carries a lower
    # pendant female spike and a thinner upright terminal spike.
    wet = h.style == "bank"
    for i, start in enumerate(top):
        w = .71+.052*i
        m.marker("spike", start, w)
        if wet and i not in (0, 3, 4):
            continue
        if wet:
            axis = ray(a+i*2.3, 1.37 if not i else .36, -3.69 if not i else 2.34)
            width = .53 if not i else .32
            if m.lod >= 2:
                bead(m, start, axis, width, h.flower, w, AWN, 4)
                continue
            stem(m, [start, along(start, axis, .22), along(start, axis, .82), add(start, axis)],
                 [.07, width, width*.86, .064], h.flower, [w]*4, 7, AWN)
            if not m.lod:
                for k in range(24):
                    angle = k*GOLD
                    hub = along(start, axis, .22+.59*k/24)
                    bead(m, hub, ray(angle, width*1.32, -.23 if not i else .29),
                         .138, mul(h.flower, 1.34), w, AWN, 4)
            continue
        for k in (-1, 1):
            d = a+.22*i+(pi if k == -1 else 0.)
            delta = ray(d, .76-.07*i, 1.46)
            end = add(start, delta)
            if m.lod < 2:
                bead(m, start, delta, .25, h.flower, w, AWN, 5)
                leaf(m, end, ray(d, .63, 1.3+.13*i), right(d), .052, (0., 0., .18),
                     mul(h.flower, 1.16), w, w+.03, AWN, 2, 1)
            else:
                leaf(m, start, mul(delta, 1.54), right(d), .34, (0., 0., .26),
                     h.flower, w, w+.03, AWN, 2 if m.lod == 2 else 1, 1)


def grass(m, h):
    count = h.count
    # Independent blade curves in a rooted sheaf, no intersecting card fans.
    for i in range(count):
        age = (i+.5)/count
        tall = age < .6
        a = i*GOLD+.74*noise(h.seed, i, 3)
        base = ray(a, (.28+age)*1.45, -6.35)
        origin = ray(a, (.32+age)*1.65)
        d = h.reach*(.23+.77*age)*(.77+.30*noise(h.seed, i, 5))
        height = h.height*(.52+.25*noise(h.seed, i, 2))*(1.-.39*age)
        if h.style == "tuft":
            height *= 1.34
        # Set the growth axis before bending. A constant offset added
        # after the curl can reverse an upwind blade at its apex.
        drift = add(ray(a, d), ray(.14, h.wind))
        heading = atan2(drift[1], drift[0])
        extent = max(hypot(*drift), .34*height)
        curl = (.27+.71*age)*height
        width = {"tuft": .19, "air": .22, "coast": .52, "bank": .39}[h.style]
        width *= .77+.38*noise(h.seed, i, 6)
        n = (9, 5, 3, 2)[m.lod]
        tip = .84+.12*noise(h.seed, i, 9)
        hand = .93 if i % 2 else -.91
        path, widths, weights = [base], [width*.38], [0.]
        for k in range(n+1):
            t = .62 if m.lod == 3 and k == 1 else k/n
            z = height*t+curl*(.58*sin(pi*t)-.74*t*t*t)
            path.append(add(origin, ray(heading+.17*hand*t, extent*t**1.42, z)))
            widths.append(width*(1.-t**2.4))
            weights.append(tip*t**1.36)
        tint = mul(h.green, .73+.52*noise(h.seed, i, 7))
        if not tall:
            tint = mix(tint, (.31, .188, .055), .82 if i % 4 == 0 else .29)
        m.marker("blade", path[-1], tip)
        strip(m, path, widths, right(heading), tint, weights, BLADE,
              (4 if h.style in ("bank", "coast") and m.lod == 0 else 2 if m.lod < 2 else 1),
              (0. if m.lod >= 2 else .62 if h.style == "coast" else .31),
              hand*(.37+.4*age), .042, .036)
    if h.style == "tuft":
        return
    for i in range(h.heads):
        a = i*GOLD+.71*noise(h.seed, i, 1)
        height = h.height*(1.-.17*i/h.heads)
        path = [PIVOT, ZERO]
        for t in (.36, .64, .8, .85, .90, .95, 1.):
            q = ray(a, h.reach*(.17+.12*i)*t**1.43, height*t)
            path.append(add(q, ray(.14, h.wind*t*t)))
        shaft(m, path, .115, mix(h.green, h.flower, .21), [0., 0., .29, .55]+
              [.71+.052*j for j in range(5)], .52)
        if h.style == "air":
            panicle(m, h, path[-5:], a)
        else:
            grains(m, h, path[-5:], a)
