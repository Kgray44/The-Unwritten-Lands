"""Original Vale herb mesh primitives. Local centimetres, Z up, ground at zero.
UV0 uses the solid part of M_HerbWind. UV1 records Arbor tissue bands.
No engine, landscape, placement, previous plant models or texture dependency.
"""
from math import cos, sin, hypot, tau

UP = (0., 0., 1.)
ZERO = (0., 0., 0.)
PIVOT = (0., 0., -8.)
GOLD = 2.399963229728653
STEM, PINNA, FERTILE, LEAF, PETAL, BLADE, AWN = 0, 4, 6, 20, 24, 26, 28


def add(a, b):
    return a[0]+b[0], a[1]+b[1], a[2]+b[2]


def mul(v, f):
    return v[0]*f, v[1]*f, v[2]*f


def along(p, direction, d):
    return add(p, mul(direction, d))


def sub(a, b):
    return a[0]-b[0], a[1]-b[1], a[2]-b[2]


def mix(a, b, t):
    return along(a, sub(b, a), t)


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def unit(v):
    return mul(v, 1./hypot(*v))


def ray(a, d=1., z=0.):
    return d*cos(a), d*sin(a), z


def right(a):
    return sin(a), -cos(a), 0.


def noise(seed, i, channel):
    """Deterministic authoring variation, independent of model and tier order."""
    x = (seed + 0x9e3779b9*(i+1) + 0x7f4a7c15*channel) & 0xffffffff
    x = ((x ^ (x >> 16))*0x7feb352d) & 0xffffffff
    x = ((x ^ (x >> 15))*0x846ca68b) & 0xffffffff
    return (x ^ (x >> 16)) / 4294967296.


def fade(f, end, t):
    return f+(end-f)*t


def frame(direction, preferred=(1., 0., 0.)):
    axis = unit(direction)
    side = cross(axis, preferred)
    if hypot(*side) < .04:
        side = cross(axis, UP if abs(axis[2]) < .8 else (0., 1., 0.))
    v = unit(side)
    return cross(v, axis), v


class Mesh:
    def __init__(self, lod):
        self.lod = lod
        self.points, self.faces, self.normals = [], [], []
        self.colors, self.uv, self.uv1 = [], [], []
        self.anchors, self.buried = [], []

    def vertex(self, p, normal, rgb, flex, u, t, tag):
        self.points.append(p)
        self.normals.append(unit(normal))
        self.colors.append((*rgb, flex))
        s = .02+.96*u
        self.uv.append((s, t))
        self.uv1.append((tag+s, t))
        return len(self.points)-1

    def join(self, a, b):
        # UE front face. Variable-width strips can terminate in a point.
        if len(b) == 1:
            for i in range(len(a)-1):
                self.faces.append((a[i], b[0], a[i+1]))
        elif len(a) == 1:
            for i in range(len(b)-1):
                self.faces.append((a[0], b[i], b[i+1]))
        else:
            if len(a) != len(b):
                raise ValueError("strip width")
            for i in range(len(a)-1):
                self.faces.extend(((a[i], b[i], a[i+1]), (a[i+1], b[i], b[i+1])))

    def marker(self, name, p, flex):
        self.anchors.append((name, p, flex))


def axis_at(path, i):
    if i == 0:
        return unit(sub(path[1], path[0]))
    if i == len(path)-1:
        return unit(sub(path[i], path[i-1]))
    # Bisect the incident unit tangents, even at unevenly sampled bends.
    return unit(add(unit(sub(path[i], path[i-1])), unit(sub(path[i+1], path[i]))))


def stem(m, path, radii, color, weights, sides, tag=STEM):
    """Transport a seam down a curved axis, preserving the specified joints."""
    side = (1., 0., 0.)
    previous = None
    for i, (p, r, w) in enumerate(zip(path, radii, weights, strict=True)):
        side, up = frame(axis_at(path, i), side)
        ring = []
        for k in range(sides+1):
            angle = tau*(k % sides)/sides
            n = add(mul(side, cos(angle)), mul(up, sin(angle)))
            rgb = mul(color, (.73+.27*i/(len(path)-1))*(.94+.09*cos(angle)))
            ring.append(m.vertex(along(p, n, r), n, rgb, w, k/sides, i/(len(path)-1), tag))
        if previous:
            m.join(previous, ring)
        if i == 0 and p[2] < -4.:
            m.buried.extend(ring[:-1])
        previous = ring


def shaft(m, path, radius, color, weights, tip=.23, sides=None):
    stem(m, path, [radius*fade(1., tip, i/(len(path)-1)) for i in range(len(path))],
         color, weights, sides or (6, 4, 3, 3)[m.lod])


def strip(m, path, widths, across, tint, weights, tag, folds=1, keel=.22, twist=0., rim=0., fleck=0.):
    """Half-width at each midrib knot. Camber, twist and asymmetric edge relief."""
    previous = None
    for i, (center, half, flex) in enumerate(zip(path, widths, weights, strict=True)):
        t = i/(len(path)-1)
        tangent = axis_at(path, i)
        side, _ = frame(tangent, across)
        normal = cross(side, tangent)
        a = twist*t
        side, normal = (add(mul(side, cos(a)), mul(normal, sin(a))),
                        sub(mul(normal, cos(a)), mul(side, sin(a))))
        row = []
        shade = (.68+.42*t)*(1.+fleck*sin(t*17.))
        for j in (range(folds+1) if half else (0,)):
            s = (2.*j/folds-1.) if half else 0.
            wave = rim*sin(17.*t+s*1.28)
            edge = s*(1.+abs(s)*wave)
            lift = keel*s*s + (wave*.45 if s else 0.)
            q = along(along(center, side, edge*half), normal, lift*half)
            n = along(normal, side, -2.*keel*s)
            color = mul(tint, shade*(1.06-.13*abs(s)+.044*s))
            row.append(m.vertex(q, n, color, flex, .5+.5*s, t, tag))
            if i == 0 and center[2] < -4.:
                m.buried.append(row[-1])
        if previous:
            m.join(previous, row)
        previous = row


def leaf(m, p, delta, across, half, bow, tint, base, tip, tag=LEAF,
         steps=None, folds=None, keel=.20, twist=0., rim=0., shape=.75):
    n = steps or (6, 4, 3, 2)[m.lod]
    path, widths, weights = [], [], []
    for k in range(n+1):
        t = k/n
        path.append(along(along(p, delta, t), bow, 4.*t*(1.-t)))
        w = 0. if k == n else (1. if n == 1 else (.14+.86*sin(.92*t*tau/2)**shape))
        widths.append(half*w)
        weights.append(fade(base, tip, t))
    strip(m, path, widths, across, tint, weights, tag, folds or (2 if m.lod < 2 else 1),
          keel, twist, rim if m.lod == 0 else 0.)


def bead(m, p, delta, width, tint, flex, tag=AWN, sides=5):
    """Small husk, seed, bud or floret seated at p."""
    x, y = frame(delta)
    normal = unit(delta)
    old = None
    for t, scale in ((0., 0.), (.4, 1.), (1., 0.)):
        pole = along(p, delta, t)
        if scale:
            row = []
            for j in range(sides+1):
                a = tau*(j % sides)/sides
                n = add(mul(x, cos(a)), mul(y, sin(a)))
                row.append(m.vertex(along(pole, n, width), n, tint, flex, j/sides, t, tag))
        else:
            row = [m.vertex(pole, mul(normal, 1 if t else -1), mul(tint, .72+.35*t), flex, .5, t, tag)]
        if old:
            m.join(old, row)
        old = row
