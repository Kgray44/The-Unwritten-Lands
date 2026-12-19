"""Portable checks and measured descriptors. No Unreal import or asset writes."""
import hashlib
import json
import math
from pathlib import Path
from struct import Struct

import Vale
from ValeGeometry import add, cross, sub, PIVOT

MATERIAL_SHA = "ffe2fd5c52762f93d4333de155328ddb37974e83bb2b1f315c94952b7d2e7289"
CAP = {0: 0., 1: .15, 2: .17, 3: .14}
MIN_SCALE = .54
MAX_SCALE = 1.4384
MIN_HEIGHT_RATIO = .84
MAX_HEIGHT_RATIO = 1.19
MAX_GRADE = .61
RECEIPT = Path(__file__).with_name("Vale.json")
VERTEX = Struct("<14f")
FACE = Struct("<3I")


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def inspect_mesh(m, budget=10000):
    """Validate at float32 precision, also used before native authoring."""
    count = len(m.points)
    require(0 < count < 65536 and 0 < len(m.faces) <= budget, "size")
    digest = hashlib.sha256()
    points, normals = [], []
    for p, n, c, uv, uv1 in zip(m.points, m.normals, m.colors, m.uv, m.uv1, strict=True):
        vertex = VERTEX.pack(*p, *n, *c, *uv, *uv1)
        floats = VERTEX.unpack(vertex)
        require(all(map(math.isfinite, floats)), "nonfinite")
        require(abs(math.hypot(*n)-1.) < 1.e-6, "unit normal")
        require(all(0. <= v <= 1. for v in c), "pigment or flex")
        require(0. < uv[0] < 1. and 0. <= uv[1] <= 1., "M_HerbWind mask")
        require(int(uv1[0]) in (0, 4, 6, 20, 24, 26, 28) and uv1[1] == uv[1] and
                abs(uv1[0] % 1.-uv[0]) < 1.e-6, "tissue coordinates")
        points.append(floats[:3])
        normals.append(floats[3:6])
        digest.update(vertex)
    used, edges = set(), set()
    for a, b, c in m.faces:
        require(0 <= min(a, b, c) and max(a, b, c) < count, "vertex index")
        for edge in ((a,b), (b,c), (c,a)):
            require(edge not in edges, "duplicate directed edge")
            edges.add(edge)
        used.update((a,b,c))
        p, q, r = points[a], points[b], points[c]
        normal = cross(sub(r, p), sub(q, p))
        require(math.hypot(*normal) > .00001, "collapsed triangle")
        require(sum(i*j for i, j in zip(normal, add(normals[a], add(normals[b], normals[c])))) > 0.,
                "reversed normal")
        x, y, z = m.uv[a], m.uv[b], m.uv[c]
        require(abs((y[0]-x[0])*(z[1]-x[1])-(z[0]-x[0])*(y[1]-x[1])) > 1.e-7, "UV area")
        digest.update(FACE.pack(a, b, c))
    require(len(used) == count and m.buried and m.anchors, "missing structure")
    for k in m.buried:
        require(m.colors[k][3] == 0. and points[k][2] <= -6., "root hinge")
    return digest.hexdigest()


def describe(name, levels, library=Vale, scale=MAX_SCALE, ratio=MAX_HEIGHT_RATIO, grade=MAX_GRADE, budget=10000):
    h = library.HABITS[name]
    require(len(levels) == 4 and [m.lod for m in levels] == [0, 1, 2, 3], "levels")
    require(all(m.anchors == levels[0].anchors for m in levels), "moved growth axis")
    triangles = [len(m.faces) for m in levels]
    require(all(a > b for a, b in zip(triangles, triangles[1:])), "tier budget")
    hashes = [inspect_mesh(m, budget) for m in levels]
    points = [p for m in levels for p in m.points]
    lo = [math.floor(min(v)) for v in zip(*points)]
    hi = [math.ceil(max(v)) for v in zip(*points)]

    # Wildwood 3a920f0f uses (Size,Size,Tall). Rotation about -8 cm
    # is capped by atan(cap*min(1,Tall/Size)). Bound offsets in the local
    # mesh axes, so native extensions still work after component scaling.
    # For the vertical term, sin(angle)/(Tall/Size) never exceeds cap.
    angle = math.atan(CAP[h.stem_class])
    s, loss = math.sin(angle), 1.-math.cos(angle)

    def motion(p):
        r = math.hypot(*p[:2])
        z = abs(p[2]-PIVOT[2])
        return r*loss+z*s*ratio, r*CAP[h.stem_class]+z*loss

    xy, dz = (math.ceil(max(v)+.15) for v in zip(*map(motion, points)))
    require(scale*math.hypot(xy, dz*ratio) < 36., "material displacement")
    root = max(math.hypot(*m.points[i][:2])+motion(m.points[i])[0] for m in levels for i in m.buried)
    depth = min(-m.points[i][2]-motion(m.points[i])[1] for m in levels for i in m.buried)
    require(depth >= 5.6, "Wildwood seat depth")
    # Whole radial sweep is conservative even where an edge crosses
    # the soil between two layer samples. Terminal rings are separate.
    reach = max(math.hypot(*p[:2])+motion(p)[0] for p in points)

    def tilted(p):
        r = math.hypot(*p[:2])+motion(p)[0]
        z = ratio*(abs(p[2])+motion(p)[1])
        tilt = min(math.atan(grade), math.atan2(z, r))
        return r*math.cos(tilt)+z*math.sin(tilt)

    slope_reach = max(map(tilted, points))
    support = 0.
    for m in levels:
        for face in m.faces:
            if min(m.points[i][2]-motion(m.points[i])[1] for i in face) <= 1.:
                support = max(support, *(math.hypot(*m.points[i][:2])+motion(m.points[i])[0] for i in face))
    padding = [xy, xy, dz]
    # LOD0 supplies the native static bounds. Include any farther points
    # from reduced tiers in the symmetric extension as well.
    for i, values in enumerate(zip(*levels[0].points)):
        padding[i] += math.ceil(max(0., min(values)-lo[i], hi[i]-max(values)))
    return dict(name=name, asset=library.path(name), habitat=h.habitat, stemClass=h.stem_class,
                vertices=[len(m.points) for m in levels], triangles=triangles,
                minCm=lo, maxCm=hi, extensionCm=padding,
                rootRadiusCm=math.ceil(root+.05), buriedCm=math.floor(depth*10)/10.,
                radiusCm=math.ceil(max(math.hypot(*p[:2]) for p in points)),
                sweptRadiusCm=math.ceil(reach+.15), supportCm=math.ceil(support+.15),
                tiltedRadiusCm=math.ceil(slope_reach+.15), anchors=len(levels[0].anchors), sha256=hashes)


def measure():
    return dict(revision=1, material=Vale.MATERIAL, materialSha256=MATERIAL_SHA, screenSizes=Vale.SIZES,
                xyScale=[MIN_SCALE, MAX_SCALE], heightRatio=[MIN_HEIGHT_RATIO, MAX_HEIGHT_RATIO],
                maxGrade=MAX_GRADE, pivotCm=list(PIVOT),
                forms=[describe(name, [Vale.model(name, j) for j in range(4)]) for name in Vale.HABITS])


def encoded(record):
    return json.dumps(record, separators=(",", ":"), allow_nan=False) + "\n"


if __name__ == "__main__":
    import sys
    if sys.argv[1:] == ["--emit"]:
        print(encoded(measure()), end="")
    elif sys.argv[1:]:
        raise SystemExit("ValeAudit.py [--emit]")
    else:
        expected = json.loads(RECEIPT.read_text(encoding="utf-8"))
        require(expected == measure(), "recipe drift")
        for row in reversed(expected["forms"]):
            for j in (2, 0, 3, 1):
                require(inspect_mesh(Vale.model(row["name"], j)) == row["sha256"][j], "generation order")
        print("PASS", len(expected["forms"]), "forms, four levels, shuffled replay")
