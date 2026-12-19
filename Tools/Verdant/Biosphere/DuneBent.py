"""Original curved blades for the native Marram patch. No world or tile queries.

The existing Marram._patch(level) supplies each seated edge, flexibility and
end point. Never reuse Marram's intermediate rows or change the terrain fit.
"""
import hashlib
from math import hypot, isfinite
from pathlib import Path
from struct import Struct

from ValeGeometry import add, along, cross, mix, mul, noise, sub, unit

PATH = "/Game/UnwrittenLands/Verdant/Biosphere/SM_DuneBent"
STOCK = "/Game/UnwrittenLands/Environment/SM_Marram"
MATERIAL = "/Game/UnwrittenLands/Environment/M_StoneGrass"
STOCK_SHA = "b1ae9d88a17987c8049ba50dde683f7ac47231655a5c4f530744942a4ef287b2"
MATERIAL_SHA = "59b1943e51f3f54cd76f3c9d7c372e577a9e31e893aa0a028671fa41625d43a6"
RECEIPT = Path(__file__).with_suffix(".json")
SIZES = [1., .18, .075]
PAD = [20, 20, 0]
VERTEX, FACE = Struct("<12f"), Struct("<3I")


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def pigment(crown, key, old, t, side):
    # A papery sheath gives way to a blue-green heart. Only some older
    # tips bleach. The existing shader adds its own age, ribs and transmission.
    seed = 11239
    dry = old[0] > old[1]
    age = .42*noise(seed, crown, 1)+.58*noise(seed, key, 2)
    green = mix((.034, .090, .041), (.084, .132, .044), age)
    fawn = mix((.106, .080, .039), (.164, .129, .067), age)
    heart = mix(green, fawn, .69+.30*age if dry else .08*age)
    sheath = mix((.028, .036, .014), (.074, .054, .023), age)
    body = mix(sheath, heart, min(1., t*(1.9+noise(seed, key, 3))))
    wear = max(0., t-.59)*max(0., noise(seed, key, 4)-.33)
    value = .80+.35*noise(seed, key, 5)+side*(noise(seed, key, 6)-.5)*.13
    return mul(mix(body, (.185, .139, .069), wear), value)


def model(stock, level):
    """Take one immutable source tier. A shared key preserves hue and arc across tiers."""
    count = (12, 6, 3)[level]
    step = (7, 5, 3)[level]
    require(len(stock.points) == 19*count*step, "unrecognized stock layout")
    out = type(stock)()
    for blade in range(19*count):
        crown, shoot = divmod(blade, count)
        key = 12*crown+shoot
        j = blade*step
        left, right = stock.points[j:j+2]
        foot = mix(left, right, .5)
        end = stock.points[j+step-1]
        rgb = stock.colors[j+step-1]
        chord = sub(end, foot)
        reach, rise = hypot(*chord[:2]), chord[2]
        require(left[2] == right[2] == -6 and rise > 0 and reach > 0, "anchor")
        width = .5*hypot(*sub(left, right))/(.38, 1., 2.7)[level]
        heading = (chord[0]/reach, chord[1]/reach, 0.)
        across = (-heading[1], heading[0], 0.)

        # A quadratic in the chord's own frame. Equal change of direction
        # near the two ends avoids the old flattened and sometimes folded tip.
        bend = min(.15+.275*noise(729, key, 1), .93*reach/rise, .83*rise/reach)
        bow = add(mul(heading, -rise*bend), (0., 0., reach*bend))
        bow = along(bow, across, (.5-noise(729, key, 2))*.26*reach)
        twist = (noise(729, key, 3)-.5)*.85
        if level == 0:
            # Spend an extra pair of triangles on the more curved shoots only.
            rows = ((0., .38), (.32, 1.05), (.60, .84), (.835, .32)) if bend > .30 else (
                    (0., .38), (.42, 1.05), (.785, .45))
        elif level == 1:
            rows = ((0., 1.), (.50, 1.48))
        else:
            rows = ((0., 2.7),)
        last = None
        for t, span in (*rows, (1., 0.)):
            centre = along(mix(foot, end, t), bow, t*(1.-t))
            tangent = unit(along(chord, bow, 1.-2.*t))
            face = unit(cross(tangent, across))
            axis = unit(along(cross(face, tangent), face, twist*t))
            front = cross(tangent, axis)
            current = len(out.points)
            for side in ((-1, 1) if span else (0,)):
                p = along(centre, axis, width*span*side)
                if t == 0.:
                    p = left if side < 0 else right
                elif t == 1.:
                    p = end
                out.vertex(p, along(front, axis, .27*side),
                           pigment(crown, key, rgb, t, side), rgb[3]*t*t, (.5+.5*side, t))
            if last is not None:
                out.faces.append((last, last+1, current))
                if span:
                    out.faces.append((last+1, current+1, current))
            last = current
    return out


def inspect(m):
    digest = hashlib.sha256()
    points, normals = [], []
    for p, n, c, uv in zip(m.points, m.normals, m.colors, m.uv, strict=True):
        raw = VERTEX.pack(*p, *n, *c, *uv)
        packed = VERTEX.unpack(raw)
        require(all(map(isfinite, packed)) and abs(hypot(*n)-1.) < 1.e-6, "bad vertex")
        require(all(0 <= v <= 1 for v in (*c, *uv)), "pigment, flex or UV")
        points.append(packed[:3])
        normals.append(packed[3:6])
        digest.update(raw)
    edges = set()
    for a, b, c in m.faces:
        for edge in ((a, b), (b, c), (c, a)):
            require(edge not in edges, "duplicate directed edge")
            edges.add(edge)
        normal = cross(sub(points[c], points[a]), sub(points[b], points[a]))
        for k in (a, b, c):
            require(sum(x*y for x, y in zip(normal, normals[k])) > 1.e-5, "folded blade")
        u, v, w = (m.uv[k] for k in (a, b, c))
        require((v[0]-u[0])*(w[1]-u[1]) > (v[1]-u[1])*(w[0]-u[0]), "UV winding")
        digest.update(FACE.pack(a, b, c))
    require({a for a, b in edges} == set(range(len(points))), "unused vertex")
    return digest.hexdigest()


def describe(levels):
    require(len(levels) == 3, "missing tiers")
    return dict(revision=1, path=PATH, stock=STOCK, material=MATERIAL, materialSha256=MATERIAL_SHA,
                stockSha256=STOCK_SHA, screenSizes=SIZES, extensionCm=PAD,
                triangles=[len(m.faces) for m in levels], vertices=[len(m.points) for m in levels],
                geometrySha256=[inspect(m) for m in levels])
