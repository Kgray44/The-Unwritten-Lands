"""Original Windward botany and stratified coastal stone. No editor imports.
Centimetres. Vertex RGB holds pigment, alpha holds bend. UV0 encodes surface.
Each crown keeps the same trunk and bough origins through the LOD chain.
"""
from math import sin, cos, tau, hypot
from random import Random

TREES = ("Pine", "Birch", "Alder", "Snag")
FLOOR = ("Fern", "Sorrel", "Fungi", "Moss", "Litter", "Deadfall",
         "Bilberry", "Sapling", "Yarrow", "Fireweed", "Oat", "Fescue",
         "Sedge", "Reed", "Lyme", "Wrack")
STONE = ("Shale", "Arch", "Stack", "Scarp")
NAMES = TREES + FLOOR + STONE
# Immutable authoring seeds. Inserting a new species must not regenerate
# an existing silhouette or invalidate a verified collision envelope.
SEED = dict(Pine=0, Birch=1, Alder=2, Snag=3, Fern=4, Sorrel=5, Fungi=6,
            Moss=7, Litter=8, Deadfall=9, Bilberry=10, Sapling=11, Yarrow=12,
            Fireweed=13, Oat=14, Fescue=15, Sedge=16, Reed=17, Lyme=18,
            Shale=19, Arch=20, Stack=21, Wrack=22, Scarp=23)
WOOD = (.105, .057, .03)
LEAF = (.084, .162, .032)
BARK = (.59, .53, .43)
UP = (0., 0., 1.)
ZERO = (0., 0., 0.)


def lod_sizes(name):
    if name in TREES:
        return [1., .38, .11] if name == "Snag" else [1., .38, .11, .046]
    return [1., .13] if name in (
        "Fern", "Fungi", "Moss", "Oat", "Fescue", "Lyme", "Sedge", "Shale", "Wrack", "Scarp") else [1.]


def add(a, b):
    return tuple(x+y for x, y in zip(a, b))


def mul(a, f):
    return tuple(x*f for x in a)


def mix(a, b, f):
    return add(mul(a, 1-f), mul(b, f))


def unit(v):
    return mul(v, 1/hypot(*v))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def at(p, angle, radius, rise):
    return add(p, (radius*cos(angle), radius*sin(angle), rise))


class Mesh:
    def __init__(self):
        self.points, self.faces, self.normals, self.uv, self.colors = [], [], [], [], []

    def v(self, p, n, c, flex, u, v):
        self.points.append(p)
        self.normals.append(unit(n))
        self.colors.append((*c, flex))
        self.uv.append((u, v))
        return len(self.points)-1

    def join(self, a, b):
        for i in range(len(a)-1):
            self.faces.extend(((a[i], b[i], a[i+1]), (a[i+1], b[i], b[i+1])))

    def stem(self, path, widths, tint=WOOD, sides=5, flex=0., bark=False, base=0.):
        prev = None
        side = (1., 0., 0.)
        for i, (p, width) in enumerate(zip(path, widths)):
            axis = unit(add(path[min(i+1, len(path)-1)], mul(path[max(0, i-1)], -1)))
            if abs(sum(x*y for x, y in zip(axis, side))) > .97:
                side = (0., 1., 0.)
            normal = unit(cross(axis, side))
            side = cross(normal, axis)
            row = []
            for j in range(sides+1):
                a = tau*j/sides
                n = add(mul(side, cos(a)), mul(normal, sin(a)))
                flute = .058*sin(5*a+i*.25)+.046*cos(7*a)
                c = mul(tint, .79+.12*cos(3*a+i*.2)+flute)
                row.append(self.v(add(p, mul(n, width*(1+flute))), n, c,
                                  base+(flex-base)*i/(len(path)-1), j/sides+(4 if bark else 2), p[2]*.016))
            if prev:
                self.join(prev, row)
            prev = row

    def bough(self, path, width, tint, top, bark=False, base=0.):
        # At the last level, keep the fork and the bend. A triangular strip
        # replaces the small limb cylinder. No view-dependent geometry.
        u = 4 if bark else 2
        d = add(path[-1], mul(path[0], -1))
        side = unit(cross(d, UP))
        face = unit(cross(side, d))
        prev = None
        for i, p in enumerate(path[:-1]):
            t = i/(len(path)-1)
            row = [self.v(add(p, mul(side, k*width*(1-.79*t))), face, tint,
                          base+(top-base)*t, u+(1+k)*.5, p[2]*.016) for k in (-1, 1)]
            if prev:
                self.join(prev, row)
            prev = row
        tip = self.v(path[-1], face, tint, top, u+.5, path[-1][2]*.016)
        self.faces.append((prev[0], tip, prev[1]))

    def leaf(self, start, end, angle, width, arch, tint, flex, kind=0, coarse=False, base=0., roll=0.,
             distant=False):
        side = (-sin(angle)*cos(roll), cos(angle)*cos(roll), sin(roll))
        prev = None
        rows = ((0, .43), (.52, 1)) if coarse else ((0, .19), (.39, 1), (.77, .64))
        if distant:
            # Keep the original joint, leaf tip and arch with two facets.
            joint = self.v(start, UP, mul(tint, .57), base, kind+.5, 0.)
            rows = ((.52, 1.02),)
        for t, span in rows:
            p = add(mix(start, end, t), mul(UP, 4*t*(1-t)*arch))
            row = []
            for s in (-1, 1):
                n = at(mul(side, .38*s), angle, -.3, 1.)
                n = add(n, (sin(angle)*sin(roll), -cos(angle)*sin(roll), cos(roll)-1))
                row.append(self.v(add(p, mul(side, width*span*s)), n, mul(tint, .57+.64*t),
                                  base+(flex-base)*t, kind+(1+s)*.5, t))
            if prev:
                # Upper surface faces the sky in UE's clockwise convention.
                self.faces.extend(((prev[0],prev[1],row[0]), (prev[1],row[1],row[0])))
            elif distant:
                self.faces.append((joint,row[1],row[0]))
            prev = row
        tip = self.v(end, UP, mul(tint, 1.16), flex, kind+.5, 1.)
        self.faces.append((prev[0], prev[1], tip))


def tree(name, lod):
    m = Mesh()
    distant = lod==3
    lod = min(lod, 2)
    pine, birch, snag = name == "Pine", name == "Birch", name == "Snag"
    rng = Random(745+SEED[name])
    rnd = rng.uniform
    height = {"Pine": 1150, "Alder": 780, "Birch": 928, "Snag": 673}[name]
    bark = BARK if birch else (.187, .14, .095) if snag else WOOD
    pigment = (.038, .112, .076) if pine else (.21, .30, .065) if birch else (.075, .19, .054)

    def axis(z):
        t = max(0, (z-380)/(height-380))
        return 4+2*sin(z*.014)+t*(54+14*sin(9*t)), -2+1.8*cos(z*.027)-29*t*t, z

    zs = [-55, 0, 24, 93, 209, 362]+[362+(height-362)*j/6 for j in range(1, 7)]
    m.stem([axis(z) for z in zs], [32, 23, 18, 16, 15, 13]+[13-(1.2 if snag else 2.1)*j
           for j in range(1, 7)], bark, (15, 9, 6)[lod], bark=birch)
    for j in range((8, 5, 0)[lod]):
        a = 2.4*j
        m.stem([axis(32), at(ZERO, a, 27, 6), at(ZERO, a+.13, 52, -6),
                at(ZERO, a-.06, 72, -56)], [8, 10, 5, 2], WOOD, 5)
    # Separate streams keep branching invariant when a detail level omits twigs.
    count = 59 if pine else 17 if snag else 24
    for j in range(count):
        rnd = Random(882*j+SEED[name]).uniform
        t = (j+rnd(.05, .85))/count
        a = j*2.39996+rnd(-.43, .43)
        z = 242+(height-270)*t
        length = (55+151*(1-t)**.53)*rnd(.72, 1.13)
        if snag:
            length *= .47
        lift = length*rnd(-.18, .39) if pine else min((height-z)*.81, length*rnd(.61, 1.6))
        start = axis(z)
        elbow = at(start, a, length*.51, lift*.32)
        end = at(elbow, a+.27, length*.5, lift*.68)
        thick = (2.8 if pine else 6.)*(1-.62*t)
        if distant:
            m.bough([start, elbow, end], thick, bark, .09, birch)
        else:
            m.stem([start, elbow, end], [thick, thick*.62, .42], bark, (6, 4, 3)[lod], .09, birch)
        if snag:
            m.stem([elbow, at(elbow, a+1.1, 23, 32)], [1.65, .31], bark, 4)
            continue
        if pine and t<.16 and j%3:
            continue
        for k in range((7, 5, 3)[lod] if pine else (10, 7, 4)[lod]):
            r = Random(9183*j+31*k+16).uniform
            side = -1 if k%2 else 1
            rot = a+side*r(.41, 1.55)
            u = r(.21, .94)
            joint = mix(start, elbow, 2*u) if u<=.5 else mix(elbow, end, 2*u-1)
            reach = r(33, 76) if pine else r(42, 98)
            top = at(joint, rot, reach, r(-47, 19) if pine else r(14, 79))
            # Keep the twig behind its foliage on all levels. Inherit
            # the primary bend at the joint and the twig bend at each leaf.
            if distant:
                m.bough([joint, top], 1.08 if pine else 1.46, WOOD, .16, base=.09*u)
            else:
                m.stem([joint, top], [1.08 if pine else 1.46, .28], WOOD, 3, .16, base=.09*u)
            for leaf in range((5, 3, 2)[lod]):
                b = rot+(leaf%2*2-1)*r(.25, 1.22)
                v = r(.12, .98)
                p = mix(joint, top, v)
                tips = r(34, 75)*(1+.25*lod)
                q = at(p, b, tips, r(-53, -9) if pine else r(-67, 8) if birch else r(-29, 46))
                width = (12 if pine else 21)*(1+.51*lod)
                color = mul(pigment, r(.62, 1.13)*(.79+.41*t))
                m.leaf(p, q, b, width, 12, color, .86, 6 if pine else 8, lod>0,
                       base=.09*u*(1-v)+.16*v, roll=r(-1.15, 1.15), distant=distant)
    return m


def floor(name, lod):
    m = Mesh()
    r = Random(SEED[name]*474).uniform
    if name == "Wrack":
        # Bleached fork and washed bivalve valves on a narrow wrack line.
        m.stem([(-76, -5, -5), (-35, 1, 3), (28, 0, 2), (66, 7, -6)],
               [2.1, 4.8, 3.7, 1.6], (.34,.24,.145), 7)
        m.stem([(-27, 0, 2), (-16, -7, 4), (23, -26, -4)],
               [3.1, 2.4, .5], (.26,.21,.145), 6)
        for k in range(17 if not lod else 6):
            base = (r(-75, 75), r(-30, 26), -1)
            angle = r(0, tau)
            size = r(3, 8)
            tint = (.44,.31,.235) if k%3 else (.65,.57,.44)
            hinge = m.v(base, UP, tint, 0, 0, 0)
            prev = None
            for j in range(10 if not lod else 6):
                t = j/(9 if not lod else 5)
                a = angle+1.85*(t-.5)
                q = at(base, a, size*(.77+.23*sin(t*tau*.5)), .7)
                inner = add(mix(q, base, .43), (0, 0, size*.27))
                rib = mul(tint, .88+.23*(j%2))
                row = [hinge,m.v(inner, UP, rib, 0, t, .57),m.v(q,UP,rib,0,t,1)]
                if prev:
                    m.faces.append((hinge, row[1], prev[1]))
                    m.join(prev[1:],row[1:])
                prev = row
        return m
    if name == "Deadfall":
        m.stem([(-98, -6, -10), (-51, 1, 6), (42, 0, 5), (89, 9, -13)], [6, 9, 6, 3], WOOD, 9)
        for j in range(6):
            p = (j*19-51, 1, 6)
            m.stem([p, at(p, j*2.4, 21, 14), at(p, j*2.4+.3, 38, -6)], [2.2, 1.2, .31])
        return m
    if name in ("Moss", "Fungi"):
        for j in range(9 if not lod else 5):
            p = at(ZERO, j*2.4, r(1, 18), -6)
            h = r(8, 21) if name=="Fungi" else r(7, 12)
            cap = at(p, j, 1, h)
            tint = (.37, .095, .018) if name=="Fungi" else (.106, .17, .026)
            size = r(2, 6) if name=="Fungi" else r(8, 15)
            if name=="Fungi":
                m.stem([p, cap], [1.2, .93], (.62, .45, .23), 5)
            m.stem([add(cap, (0, 0, -size)), cap, add(cap, (0, 0, size*.32)), add(cap, (0, 0, size*.43))],
                   [.65*size, size, .71*size, .07], mul(tint, r(.64, 1.1)), 8 if not lod else 5)
        return m

    for j in range({"Fern":11, "Sapling":1, "Bilberry":9, "Litter":28, "Sorrel":19,
                    "Reed":17, "Yarrow":12, "Fireweed":8}.get(name, 43)):
        a = j*2.4+r(-.32, .32)
        p = at(ZERO, a, r(1, 8 if name=="Fern" else 24), -8)
        if name=="Fern":
            tip = at(p, a, r(34, 70), r(25, 67))
            m.leaf(p, tip, a, .85, 21, LEAF, .45)
            for k in range(5 if lod else 10):
                t = .18+.77*k/(5 if lod else 10)
                lo, hi = next((a0,a1) for a0,a1 in ((0,.39),(.39,.77),(.77,1.)) if t<=a1)
                rib = lambda f: add(mix(p, tip, f), mul(UP, 84*f*(1-f)))
                joint = mix(rib(lo), rib(hi), (t-lo)/(hi-lo))
                for side in (-1, 1):
                    b = a+side*1.04
                    m.leaf(joint, at(joint, b, 16-12*t, -2), b, 3.1 if lod else 1.68, 2,
                           mul(LEAF, .75+.72*t), .52, coarse=True, base=.45*t)
        elif name in ("Bilberry", "Sapling", "Fireweed", "Yarrow", "Reed"):
            h = {"Bilberry":62, "Sapling":168, "Fireweed":103, "Yarrow":78, "Reed":128}[name]*r(.58, 1.17)
            tip = at(p, a, r(7, 24), h)
            m.stem([p, tip], [1.9 if name=="Sapling" else .57, .21], WOOD if name=="Sapling" else LEAF, 4, .36)
            for k in range(23 if name=="Sapling" else 7):
                t = .18+.78*r(0, 1)
                b = k*2.4
                q = mix(p, tip, t)
                length = 58*(1.23-t) if name=="Sapling" else 34 if name=="Reed" else r(11, 23)
                m.leaf(q, at(q, b, length, r(-6, 11)), b, 5 if name=="Bilberry" else 2, 5,
                       mul(LEAF, r(.7, 1.28)), .71, coarse=True, base=.36*t)
            if name in ("Fireweed", "Yarrow"):
                pink = name=="Fireweed"
                for k in range(13):
                    b = k*2.4
                    q = mix(tip, p, (k*1.96 if pink else r(0, 2))/h)
                    m.leaf(q, at(q, b, r(4, 9), 3), b, 2.8, 1,
                           (.76, .075, .27) if pink else (.81, .7, .42), .55, coarse=True, base=.36)
            elif name=="Reed":
                m.stem([mix(tip, p, 14/h), tip], [1.21, 1.03], (.18, .089, .03), 5, .36, base=.36*(1-14/h))
        elif name in ("Sorrel", "Litter"):
            fallen = name=="Litter"
            tint = (.235, .103, .026) if fallen else (.107, .226, .037)
            m.leaf(p, at(p, a, r(12, 23), r(10, 12) if fallen else r(14, 27)), a,
                   4.6, 5, mul(tint, r(.51, 1.28)), 0. if fallen else .48)
        else:
            height, color = {"Oat":(87,(.37,.284,.09)), "Fescue":(48,(.136,.19,.057)),
                             "Sedge":(68,(.109,.211,.056)), "Lyme":(73,(.148,.228,.16))}[name]
            tip = at(p, a, r(9, 36), height*r(.49, 1.1))
            m.leaf(p, tip, a, r(.65, 1.76), 11, mul(color, r(.61, 1.09)), .95, coarse=bool(lod))
            if name=="Oat" and j%3==0:
                m.leaf(tip, at(tip, a, 7, 14), a, 1.83, 3, (.59,.43,.17), .97, coarse=True, base=.95)
    return m

def rock(name, lod):
    m = Mesh()
    rng = Random(472+SEED[name])
    r = rng.uniform

    def bed(center, width, length, height, tint, angle, rake):
        # A common dipping plane continues across the fractured faces.
        n = (10, 7, 6)[lod]
        rough = [r(.82, 1.15) for _ in range(n)]
        prev = None
        for z, scale, nz in ((-.5, .74, -.6), (-.29, 1., -.13), (.31, .95, .22), (.5, .77, .82)):
            row = []
            for j in range(n+1):
                a = j*tau/n
                radial = scale*rough[j%n]*(1+.035*cos(5*a+z))
                x, y = cos(a)*width*radial, sin(a)*length*radial
                p = add(center, (x*cos(angle)-y*sin(angle), x*sin(angle)+y*cos(angle),
                                 height*z+rake*y+height*.037*cos(3*a)))
                normal = at(ZERO, a+angle, 1-abs(nz), nz)
                row.append(m.v(p, normal, mul(tint, .77+.32*z+.09*sin(a*4)), 0, j/n, z))
            if prev:
                m.join(prev, row)
            else:
                # A rim fan can turn over across an inward fracture. Each
                # shelf is star-shaped about its local centre, even at LOD1.
                bottom = m.v(add(center, (0, 0, -.5*height)), (0, 0, -1), tint, 0, .5, 0)
                m.faces.extend((bottom, a, b) for a, b in zip(row, row[1:]))
            prev = row
        cap = m.v(add(center, (0, 0, .51*height)), UP, tint, 0, .5, 1)
        m.faces.extend((a, cap, b) for a, b in zip(prev, prev[1:]))
    if name=="Scarp":
        # Thin rock exposed where the soil has slipped. Three dipping
        # seams with staggered joints. Each bed returns inside the slope.
        for j in range(3):
            tint = ((.178,.155,.125),(.128,.138,.145),(.202,.2,.155))[j]
            pivot = (-23,34,-8)[j]
            for side in (-1,1):
                edge=side*r(107.,125.)
                mid=(edge+pivot)*.5
                bed((mid,(j-1)*49.+mid*.094,-5),.45*abs(edge-pivot),31.,
                    r(25.,32.),mul(tint,r(.81,1.16)),.094,.045)
    elif name=="Shale":
        for j in range(19 if not lod else 8):
            s = r(2, 11)
            bed(at(ZERO, j*2.4, r(0, 26), -1), s, s*.65, s*.89, (.16,.145,.127), r(-.5,.5), .12)
    else:
        slate = (.127, .14, .147)
        # A sea arch has a true opening. Separate columns terminate at
        # staggered heights, with a continuous tilted lintel and broken toe.
        for sign in (-1, 1):
            top = (1510 if sign>0 else 1270) if name=="Arch" else (1770 if sign>0 else 570)
            y = sign*(1000 if name=="Arch" else 370)
            bed((0,y,-1660), 666, 705, 3900, slate, .04, .08)
            for i in range(12):
                width = (1-i*.044)*r(.91, 1.08)
                y0 = y-sign*max(0, i-6)*47
                z = i*top/12
                bed((34*sin(i*1.2),y0,z), 624*width, 616*width, top/7.2,
                    mul(slate,r(.79,1.31)), .13*sin(i*.61), .12)
            for i in range(21):
                a = r(0,tau)
                radius = r(110, 289)
                p = at((0,y,-220),a,r(390,566),0)
                bed(p,radius,radius*.73,r(590,1380),mul(slate,r(.61,1.26)),.25,.12)
        if name=="Arch":
            for j in range(4):
                bed((0,0,989+81*j), 395-36*j, 1009-61*j, 187,
                    mul(slate, .89+.08*j), .035, .12)
            for j in range(11):
                y = j*110-550
                bed((21,y,941+.12*y-105*(y/550)**2), 302, 113, 214, slate,.12,.11)
    return m


def model(name, lod):
    if name in TREES:
        return tree(name, lod)
    if name in FLOOR:
        return floor(name, lod)
    return rock(name, lod)
