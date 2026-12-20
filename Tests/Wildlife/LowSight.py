"""Reconstruct 454 contacts and deer sight on the recorded Wildwood terrain.

The posture pairs are counterfactual samples. No character was moved.
"""
import hashlib
import itertools
import math
from pathlib import Path
import re
import struct
import sys


def need(ok, what):
    if not ok:
        raise ValueError(what)


def add(a, b, u=1.):
    return tuple(x+u*y for x, y in zip(a, b, strict=True))


def dot(a, b):
    return sum(x*y for x, y in zip(a, b, strict=True))


def unit(a):
    return tuple(k/math.hypot(*a) for k in a)


def gap(a, b, c, d, radius):
    # Check the four sides of the quadratic on [0,1]^2 and any interior minimum.
    u, v, w = add(b, a, -1), add(d, c, -1), add(a, c, -1)
    aa, ab, bb, ac, bc = dot(u, u), dot(u, v), dot(v, v), dot(u, w), dot(v, w)
    clamp = lambda x: min(1., max(0., x))
    tests = [(s, clamp((bc+ab*s)/bb)) for s in (0., 1.)]
    tests += [(clamp((ab*t-ac)/aa), t) for t in (0., 1.)]
    disc = aa*bb-ab*ab
    if disc > 1.e-12*aa*bb:
        s, t = (ab*bc-bb*ac)/disc, (aa*bc-ab*ac)/disc
        if 0 <= s <= 1 and 0 <= t <= 1:
            tests.append((s, t))
    return min(math.dist(add(a, u, s), add(c, v, t)) for s, t in tests)-radius


def wood(source):
    text = (source/'Verdant/Relics/Bodies.h').read_text()
    group = text[text.index('    constexpr void Chamber'):text.index('    constexpr void Plate')]
    need(hashlib.sha256(group.encode()).hexdigest() ==
         '675836de05343a1e3b80c4261df5e61ca8e8dab1c2522cb039575c2bb268be55', 'changed chamber')
    for s in (-1., 1.):
        for i in (6., 79.):
            yield (i, 39*s, -1.), (i-2., 39*s, 53.), 6.8
        yield (6., 39*s, 13.), (78., 40*s, 16.), 5.8
        yield (6., 39*s, 48.), (78., 40*s, 45.), 5.6
        yield (33., 42*s, 32.), (76., 39*s, 38.), 4.5
        yield (7., 27*s, 64.), (94., 25*s, 63.), 5.8
        yield (95., 24*s, 61.), (109., 10*s, 34.), 6.5
    for i in (6., 79.):
        yield (i, -33., 63.), (i, 33., 63.), 6.
    yield (7., -1., 69.), (96., -3., 66.), 6.5
    yield (10., 12., 67.), (91., 14., 66.), 4.3
    yield (96., -3., 66.), (109., -1., 33.), 6.
    yield (109., 0., 34.), (111.5, 0., -1.5), 6.2


def calibrated(texts, bodies):
    xyz = r'X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)'
    pairs = 0
    for raw in texts:
        for visit in raw.split('VALLEY_GENESIS recipe=8 digest=845b1ddb ')[1:]:
            need('WOODLAND_BODY installed=1 version=3303 ' in visit and
                 'WILDS_WALK stop=pass key=2712963596 ' in visit, 'wrong control')
            for view in ('approach', 'roof', 'return'):
                key = f'view={view} key=2712963596 generation='
                eyes = re.findall('WILDS_SCREEN '+key+r'(\d+) event=10167019767438754 [^\n]*?eye='+xyz+
                                  ' feet='+xyz, visit)
                need(len(eyes) == 1, 'missing view')
                generation, *data = eyes[0]
                eye, foot = tuple(map(float, data[:3])), tuple(map(float, data[3:]))
                seen = re.findall('WILDS_OPTICS '+key+generation+
                                  r' event=10167019767438754 instance=0 tier=(\d+) faces=\d+ physical=(\d+) ',
                                  visit)
                offsets = itertools.product((-21., 0., 21.), (-11., 0., 11.), (11.82, 27.))
                mask = sum((1 << i) for i, delta in enumerate(offsets)
                           if min(gap(eye, add(foot, delta), *b) for b in bodies) < 0.)
                need(seen == [(str(j), str(mask)) for j in range(4)], 'wrong physical mask')
                pairs += 72
    need(pairs == 648, 'missing return')
    return pairs


def height(grid, x, y):
    x, y = x/400.+128., y/400.+128.
    i, j = math.floor(x), math.floor(y)
    need(0 <= i < 256 and 0 <= j < 256, 'outside Wildwood')
    a, b, k = x-i, y-j, 257*j+i
    if a+b <= 1.:
        return (1.-a-b)*grid[k]+a*grid[k+1]+b*grid[k+257]
    return (a+b-1.)*grid[k+258]+(1.-a)*grid[k+257]+(1.-b)*grid[k+1]


def ground_gap(grid, a, b):
    # On each triangle the difference from a sightline is affine.
    # Evaluate every cell edge and each anti-diagonal, including seams.
    ts = {0., 1.}
    for s, t in ((a[0], b[0]), (a[1], b[1]), (a[0]+a[1], b[0]+b[1])):
        for i in range(math.floor(min(s, t)/400.)+1, math.ceil(max(s, t)/400.)):
            ts.add((400.*i-s)/(t-s))
    travel = add(b, a, -1.)
    return min(z-height(grid, x, y) for x, y, z in (add(a, travel, t) for t in ts))


def den(grid, bodies):
    x, y = -29931.60948483646, 23823.90068349247
    lip = x, y, height(grid, x, y)
    dx, dy = .5908835846268512, -.806756834131898
    forward = unit((dx, dy, -.020*dx+.095*dy))
    up = unit((.020, -.095, 1.))
    i, j, k = up
    a, b, c = forward
    side = j*c-k*b, k*a-i*c, i*b-j*a

    def local(p):
        return tuple(dot(axis, add(p, lip, -1.)) for axis in (forward, side, up))

    pocket = add(lip, (dx, dy, -.020*dx+.095*dy), 52.)
    need(math.dist(local(pocket), (52.203, 0., 0.)) < .001, 'changed seated control')
    eye = add(pocket, (0., 0., 17.))
    counts = [0]*4
    for d in range(90, 521, 5):
        fx, fy = x-d*dx, y-d*dy
        result = 0
        for h in (148., 103.):
            head = fx, fy, height(grid, fx, fy)+h
            nearest = min(gap(local(eye), local(head), *body) for body in bodies)
            result = 2*result+int(min(nearest, ground_gap(grid, eye, head)) < 0.)
        counts[result] += 1
    return counts


def herd(grid, text):
    # First complete stationary sighting of each deer on the first visit.
    # A third individual uses the actual smaller alarm eye.
    first = text.split('VALLEY_GENESIS recipe=8 digest=845b1ddb ')[1]
    samples = re.findall(r'WILDS_PATH kind=8 id=(\d+) time=[\d.]+ xyz=([-\d.,]+) valid=1 effort=0\.000', first)
    members = {}
    for identity, point in samples:
        if identity in members:
            continue
        x, y, z = map(float, point.split(','))
        floor = height(grid, x, y)
        size = min((1., .93, .76), key=lambda r: abs(z-floor-74.*r))
        need(abs(z-floor-74.*size) < .02, 'different deer contact')
        members[identity] = x, y, floor+112.*size
    need(len(members) >= 3, 'no deer')
    counts = [0]*4
    changed = []
    for identity, eye in members.items():
        for distance in (1200., 1600., 2000.):
            for bearing in range(0, 360, 5):
                theta = math.radians(bearing)
                x = eye[0]+math.cos(theta)*distance
                y = eye[1]+math.sin(theta)*distance
                floor = height(grid, x, y)
                if abs(floor-eye[2]) >= 400.:
                    continue
                stand, low = (ground_gap(grid, eye, (x, y, floor+h)) for h in (148., 103.))
                need(low <= stand+.0001, 'terrain incorrectly more visible')
                counts[2*int(stand <= 0)+int(low <= 0)] += 1
                if stand > 0 > low:
                    changed.append((min(stand, -low), identity, distance, bearing, stand, low))
    return len(members), counts, max(changed, default=None)


def blockers(terrain, survey):
    import csv
    roots, trunks = [], []
    for path, field, digest in (
        (terrain.with_name('WildwoodMixed.csv'), 'Root',
         '22dc23bb97facbdc65c81907c3b8b27b18f2ed8acb1670d281c7118309684db9'),
        (survey, 'RadiusM', '647dff822f345ca899cae5d83319e7c2da11dc2a076b8c85ba3a4ef340a1f51d')):
        need(hashlib.sha256(path.read_bytes()).hexdigest() == digest, 'changed stand survey')
        with path.open() as f:
            for row in csv.DictReader(f):
                if row.get('Realized', '1') != '1':
                    continue
                x, y, r = (100.*float(row[k]) for k in ('X', 'Y', field))
                if math.hypot(x+8794.898, y-9987.629) > 2100.+r:
                    continue
                roots.append((x, y, r))
                if field == 'RadiusM':
                    trunks.append((x, y, r))
                elif row['Body'] == '1':
                    # Conservative XY projection of ForestPacking::BodyFits,
                    # including the 2 mm tolerance for the accepted proxy.
                    theta = math.radians(float(row['Yaw']))
                    u, v = math.cos(theta), math.sin(theta)
                    scale = float(row['Scale'])
                    trunks.append((x+(4.*u+2.*v)*scale, y+(4.*v-2.*u)*scale, 16.*scale+.2))
    return roots, trunks


def free(circles, start, end):
    x, y = start[:2]
    u, v = end[0]-x, end[1]-y
    span = u*u+v*v
    def edge(a, b, r):
        t = min(1., max(0., ((a-x)*u+(b-y)*v)/span)) if span else 0.
        return math.hypot(x+t*u-a, y+t*v-b)-r
    return min(edge(*circle) for circle in circles)


def trio(grid, texts, circles):
    # Retain the three simultaneous members. Seeing *any* one observer
    # from *any* of these eyes is sufficient to start an alarm.
    points = []
    for text in texts:
        visit = text.split('VALLEY_GENESIS recipe=8 digest=845b1ddb ')[1]
        eyes, times = [], set()
        for member, size in ((4277428831, 1.), (3811590713, .93), (2633566187, .76)):
            row = re.search(rf'WILDS_PATH kind=8 id={member} time=([\d.]+) xyz=([-\d.,]+) valid=1 effort=0\.000', visit)
            need(row, 'missing deer')
            times.add(row[1])
            x, y, z = map(float, row[2].split(','))
            floor = height(grid, x, y)
            need(abs(z-floor-74.*size) < .02, 'different deer contact')
            eyes.append((x, y, floor+112.*size))
        need(len(times) == 1, 'mixed times')
        points.append(eyes)
    need(all(p == points[0] for p in points), 'different herd on return')
    eyes = points[0]
    cx, cy = (-8794.898, 9987.629)

    def view(x, y, lift=0.):
        z = height(grid, x, y)+lift
        # At rest for 1 s, not already alarmed. Apply the 22 m radius
        # and vertical cutoff independently. Ineligible members cannot cause an alarm.
        eligible = [abs(z-c) < 400. and math.hypot(a-x, b-y) < 2200. for a, b, c in eyes]
        if not any(eligible):
            return None
        return tuple(tuple(ground_gap(grid, p, (x, y, z+h)) if eligible[i] else -math.inf
                           for i, p in enumerate(eyes)) for h in (148., 103.))

    def compare(step, phase):
        counts = [0]*5
        changes = []
        for distance in range(1100, 2401, step):
            for angle in range(phase, 360, 2):
                bearing = math.radians(angle)
                x, y = cx+distance*math.cos(bearing), cy+distance*math.sin(bearing)
                result = view(x, y)
                if result is None:
                    counts[4] += 1
                    continue
                stand, low = map(max, result)
                counts[2*int(stand <= 0)+int(low <= 0)] += 1
                if stand > 0 > low:
                    end = (x, y)
                    i = result[0].index(stand)
                    margin = free(circles[1], eyes[i], end)
                    foot = free(circles[0], end, end)
                    changes.append((min(stand, -low), x, y, result, margin, foot, i))
        return counts, sorted(changes, reverse=True)
    result = []
    for counts, candidates in (compare(50, 0), compare(50, 1)):
        passed = [item for item in candidates if item[4] >= 5. and item[5] >= 50.]
        need(passed and len(passed) < len(candidates), 'missing masks or changes')
        need(counts[2] == 0 and sum(counts) == 4860, 'sweep')
        margin, x, y, rays, edge, space, index = max(passed)
        need(index == 2 and margin > 9., 'missing third deer')
        # Include movement-component hover and slope clearance sensitivity.
        # The actual capsule feet must be recorded in the native comparison.
        ranges = []
        for dx, dy in itertools.product((-5., 0., 5.), repeat=2):
            end = (x+dx, y+dy)
            need(free(circles[0], end, end) >= 45. and free(circles[1], eyes[2], end) > 0.,
                 'projected support')
            for dz in (0., 10.):
                pair = view(*end, dz)
                need(pair, 'no deer in reach')
                stand, low = map(max, pair)
                need(stand > 0 > low, 'stance does not change whole-herd visibility')
                ranges.append(min(stand, -low))
        result.append((counts, len(passed), (x, y, height(grid, x, y)), rays, edge, space, min(ranges)))
    return result


def run(source, terrain, first, loaded, survey):
    data = terrain.read_bytes()
    need(hashlib.sha256(data).hexdigest() ==
         'eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752', 'terrain')
    grid = struct.unpack('<66049i', data)
    visits = [p.read_text(errors='replace') for p in (first, loaded)]
    bodies = tuple(wood(source))
    need(len(bodies) == 20, 'wood layout')
    print('matched physical bits', calibrated(visits, bodies))
    print('clear both, low blocked, standing blocked, both blocked')
    arch = den(grid, bodies)
    need(arch == [87, 0, 0, 0], 'changed arch sight')
    print('arch', arch)
    deer = herd(grid, visits[0])
    need(deer[:2] == (12, [2268, 16, 0, 20]), 'changed deer replay')
    print('deer', deer)
    for record in trio(grid, visits, blockers(terrain, survey)):
        print('herd with no eligible member counted last', record)


if __name__ == '__main__':
    run(*map(Path, sys.argv[1:]))
