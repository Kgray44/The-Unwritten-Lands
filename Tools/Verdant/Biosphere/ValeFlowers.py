"""Flower heads with authored corollas, pollen, buds and bracts, in cm."""
from math import sin, cos, tau, pi
from ValeGeometry import (UP, ZERO, PIVOT, GOLD, PETAL, LEAF, add, sub, mul, along, unit, mix, ray,
                          right, frame, fade, shaft, leaf, stem, strip, bead, noise)


def rosette(m, h, count, size):
    # Narrow living centre, older leaves splaying over the litter.
    for i in range(count):
        f = (i+.5)/count
        a = i*GOLD+.29*noise(h.seed, i, 21)
        d = size*(.7+.29*noise(h.seed, i, 19))
        delta = ray(a, d*(.47+.57*f), d*(.78-.63*f))
        color = mul(h.green, 1.17-.34*f)
        leaf(m, ZERO, delta, right(a), .18*d, ray(a, -.08*d, .23*d), color,
             0., .36, twist=.32*sin(i), rim=.12, shape=.62)


def radiate(m, h, p, axis, size, a, edge=False):
    # Two sides of the same head differ in lift. Rays are individually
    # channelled and open toward a domed receptacle, leaving real gaps.
    x, y = frame(axis)
    lod = m.lod
    daisy = h.style == "sun"
    count = ((14, 14, 10, 7)[lod] if daisy else 5)
    gold = (.65, .31, .024)
    shaft(m, [along(p, axis, -.24*size), p], .13*size, h.green, [.93, .93], 2.,
          (9, 6, 4, 3)[lod])
    bead(m, p, mul(axis, .28*size), .31*size, gold, .93, PETAL, (12, 9, 6, 4)[lod])
    for j in range(count):
        b = a+tau*(j+.05*sin(j*5.))/count
        u = add(mul(x, cos(b)), mul(y, sin(b)))
        side = sub(mul(x, sin(b)), mul(y, cos(b)))
        length = size*(1.+.071*sin(7.*b))
        lift = .18*sin(5*b+1.)+(.08 if daisy else .31)
        # Edge tiers retain a cupped middle station at distance. Lateral
        # coverage can grow without moving the centre or lengthening rays.
        steps = (6, 4, 2, 2 if edge else 1)[lod]
        path, widths, weights = [], [], []
        for k in range(steps+1):
            t = k/steps
            radius = (.1+.9*t)*length
            cup = (0., .018, .065, .115)[lod] if edge else 0.
            path.append(along(along(p, u, radius), axis, length*(t*lift+(.11+cup)*sin(t*pi))))
            extent = ((.24, .24, .33, .44)[lod] if daisy else (.59 if lod == 3 else .51))*size
            if edge:
                extent *= (1., 1.04, 1.12, 1.18)[lod]
            widths.append(extent*(.24+.76*sin(t*2.31)**1.16))
            weights.append(.93+.04*t)
        tint = mul(h.flower, .88+.095*sin(7.*b))
        strip(m, path, widths, side, tint, weights, PETAL, (4, 2, 1, 1)[lod],
              .24, .26*sin(j*3.), .16)
        if lod <= 1:
            # A warm throat at the base of each ray.
            n = 5 if not lod else 3
            for q in range(len(m.points)-(steps+1)*n, len(m.points)):
                f = m.uv[q][1]
                c = m.colors[q]
                m.colors[q] = (*mix(c[:3], (.51, .211, .017) if daisy else (.54, .173, .146),
                                         max(0., .69-1.9*f)), c[3])
    if lod < 2:
        for j in range((31 if daisy else 10) if lod == 0 else 7):
            angle = j*GOLD
            r = (.26*((j+.7)/31.)**.5 if daisy and not lod else .21)
            u = add(mul(x, cos(angle)), mul(y, sin(angle)))
            q = along(along(p, u, r*size), axis, .114*size)
            tip = along(q, axis, size*(.23-.32*r+.035*sin(j)))
            bead(m, q, sub(tip, q), .047*size, mul(gold, .82+.32*sin(j)), .93, PETAL, 4)
            if not lod:
                bead(m, tip, mul(axis, size*.056), .033*size, (.79, .531, .062), .93, PETAL, 3)
        for j in range(6):
            b = a+j*tau/6
            u = add(mul(x, cos(b)), mul(y, sin(b)))
            leaf(m, along(p, axis, -.24*size), along(mul(u, size*.47), axis, size*.18),
                 sub(mul(x, sin(b)), mul(y, cos(b))), .082*size, mul(axis, -.042*size),
                 h.green, .93, .93, LEAF, 3, 1)


def bell(m, h, p, axis, size, a):
    # A fused, deeply lobed hanging bell. One annular strip, open throat,
    # central style and short reflexed green sepals around the attachment.
    x, y = frame(axis)
    lod = m.lod
    n = (30, 20, 10, 5)[lod]
    levels = ((0., .17, 0.), (.17, .55, 0.), (.64, .74, .09), (.83, .88, .45), (1., 1., 1.))
    if lod == 2:
        levels = levels[::2]
    if lod == 3:
        levels = (levels[0], levels[-1])
    last = None
    for t, w, lobe in levels:
        row = []
        for j in range(n+1):
            u = (j % n)/n
            b = a+tau*u
            scallop = (1.+cos(5*tau*u))*.5
            length = size*(t+.23*lobe*scallop)
            radius = size*w*(.47+.078*scallop)
            norm = add(mul(x, cos(b)), mul(y, sin(b)))
            q = along(along(p, axis, length), norm, radius)
            color = mix(h.flower, (.53, .41, .72), .31*t+.12*(1.-scallop))
            row.append(m.vertex(q, along(norm, axis, -.43), color, .93+.043*t, u, t, PETAL))
        if last:
            m.join(last, row)
        last = row
    if lod <= 1:
        shaft(m, [p, along(p, axis, 1.14*size)], .034*size, (.59, .39, .25), [.93, .97], .54, 4)
        for j in range(5):
            b = a+j*tau/5
            u = add(mul(x, cos(b)), mul(y, sin(b)))
            leaf(m, p, along(mul(u, .41*size), axis, .23*size),
                 sub(mul(x, sin(b)), mul(y, cos(b))), .068*size, mul(axis, -.074*size),
                 h.green, .93, .94, LEAF, 3, 1)


def raceme(m, h, path, weights, a, edge=False):
    # Alternate standards and two swept wings around a keel. Flowers
    # diminish to upright pale buds as the inflorescence narrows.
    for k, p in enumerate(path):
        f = k/(len(path)-1)
        w = weights[k]
        m.marker("whorl", p, w)
        length = 1.76-1.08*f
        n = 4 if f < .81 else 3
        if m.lod == 3:
            n = 3
        for j in range(n):
            b = a+j*tau/n+GOLD*k
            u = ray(b)
            delta = ray(b, length*(1.-.61*f), length*(.51+.57*f))
            color = mix(h.flower, (.52, .41, .59), f*f*.81)
            if edge and m.lod >= 2:
                # Paired wings resolve as one folded keel. Retain the deep
                # gaps between whorls and the taper into the terminal bud.
                if m.lod == 3:
                    mid = along(along(p, delta, .48), UP, .21*length)
                    strip(m, [p, mid, add(p, delta)], [0., 1.13*length, 0.],
                          right(b), color, [w]*3, PETAL, 1, .48, .24)
                else:
                    leaf(m, p, delta, right(b), 1.02*length, mul(UP, .21*length), color, w, w,
                         PETAL, 2, 1, .48, .24)
                continue
            if m.lod >= 2 or k == len(path)-1:
                leaf(m, p, delta, right(b), length*(.53 if m.lod == 2 else .68), mul(UP, .16*length), color, w, w,
                     PETAL, 2 if m.lod == 2 else 1, 1, .3)
                continue
            leaf(m, p, delta, right(b), (.62 if edge and m.lod else .41)*length, mul(u, .29*length), color, w, w, PETAL,
                 4 if not m.lod else 2, 2, .51, .12)
            for sign in (-1, 1):
                leaf(m, p, ray(b+sign*.22, 1.05*length, .13*length), right(b),
                     .17*length, mul(UP, -.11*length), mul(color, .66), w, w,
                     PETAL, 3 if not m.lod else 1, 1, .24, sign*.84)
            if not m.lod:
                bead(m, p, ray(b, .98*length, .25*length), .153*length,
                     (.64, .54, .38), w, PETAL, 5)


def flower(m, h, edge=False):
    rosette(m, h, 9 if h.style == "star" else 6, h.reach*.8)
    for i in range(h.count):
        a = GOLD*i+noise(h.seed, i, 2)*.73
        x = h.reach*(.22+.76*i/h.count)
        height = h.height*(1.-.37*i/h.count)
        path = [PIVOT, ZERO]+[add(ray(a, x*t**1.4, height*t), ray(a+1.25, .11*x*sin(pi*t)))
                              for t in (.19, .36, .53, .71)]
        weights = [0., 0., .14, .27, .43, .61]
        if h.style == "bell":
            # A bowed neck hangs over the open corolla.
            path.append(ray(a, x, height-2.))
            for k in range(1, (9, 6, 4, 3)[m.lod]+1):
                bend = 2.67*k/(9, 6, 4, 3)[m.lod]
                path.append(ray(a, x+2.*(1.-cos(bend)), height-2.+2.*sin(bend)))
        elif h.style == "spire":
            path.extend(ray(a, x*(1.+.37*j/8.), height*(.74+.26*j/8.)) for j in range(9))
        else:
            path.append(ray(a, x, height))
        weights.extend(fade(.61, .93, (j+1)/(len(path)-6)) for j in range(len(path)-6))
        shaft(m, path, .19 if h.style == "spire" else .111, h.green, weights, .48)
        for j in range(2, 5 if h.style != "star" else 3):
            p, f = path[j], weights[j]
            b = a+GOLD*j
            if h.style == "spire":
                hub = add(p, ray(b, 5.1, 3.2))
                shaft(m, [p, hub], .083, h.green, [f, f+.07], .55, 3)
                for l in range(7):
                    d = b+l*tau/7
                    leaf(m, hub, ray(d, 4.2+.63*sin(l), 1.15), right(d), .65, mul(UP, 1.2),
                         h.green, f+.07, f+.13, twist=.14)
            else:
                for sign in (-1, 1) if h.style == "sun" else (1,):
                    d = b+sign*pi*.5
                    length = h.reach*(.74-.095*j)
                    leaf(m, p, ray(d, length, .35*length), right(d), .16*length,
                         mul(UP, .28*length), h.green, f, f+.1, twist=sign*.32, rim=.1)
        p = path[-1]
        m.marker("bloom", p, .93)
        if h.style == "bell":
            bell(m, h, p, unit(ray(a, .44, -1.)), 2.56, a)
        elif h.style == "spire":
            raceme(m, h, path[6:], weights[6:], a, edge)
        elif i == h.count-1 and h.count > 2:
            bead(m, p, ray(a, .44, 1.29), .41, mix(h.green, h.flower, .28), .93, LEAF, 7)
        else:
            radiate(m, h, p, unit(ray(a, .31, 1.)), (2.48 if h.style == "sun" else 1.22), a, edge)
