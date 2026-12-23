"""Two source LODs for the accepted Windward Scarp. No placement or asset I/O.

Pass the existing Landscape Flora module and the dry survey from RibSite.
Keep positions in mesh centimetres and the original UV0 parameterization.
"""
from math import acos, hypot
from pathlib import Path

NEUTRAL = (.146, .135, .116)


def add(a, b):
    return tuple(x+y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def mul(a, s):
    return tuple(x*s for x in a)


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return (y*w-z*v, z*u-x*w, x*v-y*u)


def unit(a):
    return mul(a, 1./hypot(*a))


def ramp(a, b, x):
    u = min(1., max(0., (x-a)/(b-a)))
    return u*u*(3.-2.*u)


class Exposure:
    """Restrict first qualification to the accepted uphill Windward transform."""
    def __init__(self, path):
        rows = [line.split() for line in Path(path).read_text(encoding="utf-8-sig").splitlines()]
        if [row[0] for row in rows] != ["site"]+["node"]*9+["camera"]:
            raise ValueError("Use RibSite output on original 84a44bd3")
        self.nodes = [tuple(map(float, r[1:])) for r in rows[1:10]]
        self.eyes = tuple(map(float, rows[-1][1:]))
        x, y, z, a, b, w, h = map(float, rows[0][1:])
        if any(not abs(v-t) <= .00001 for v, t in zip((x,y,z,a,b,w,h),
                (11.57705,148.15931,71.30703,1.2025,.5375,1.32148,1.02817))):
            raise ValueError("Scarp is outside the V01 trial")
        up = unit((-a,-b,1.))
        along = unit((b,-a,0.))
        self.axes = (mul(along,w),mul(cross(up,along),h),mul(up,.9))
        self.origin = sub((x,y,z),mul(up,.012))
        self.reach = hypot(1.61*w,.96*h)+.17
        self.anchor = (x,y,z)

    def world(self, point):
        p = self.origin
        for axis, v in zip(self.axes, point):
            p = add(p, mul(axis, .01*v))
        return p

    def local_normal(self, n):
        return unit(tuple(dot(n, axis) for axis in self.axes))

    def world_normal(self, n):
        r = (0.,0.,0.)
        for v, axis in zip(n, self.axes):
            r = add(r, mul(axis, v/dot(axis, axis)))
        return unit(r)

    def ground(self, p):
        x, y = (p[0]-8.)*.25, (p[1]-144.)*.25
        if not (0. <= x < 2. and 0. <= y < 2.):
            raise ValueError("Point outside the measured Island lattice")
        k = int(x)+3*int(y)
        u, v = x-int(x), y-int(y)
        weights = (abs(1.-u-v),min(u,1.-v),min(v,1.-u))
        nodes = [self.nodes[n] for n in (k+(4 if u+v>1. else 0), k+1, k+3)]
        a, b, c = [mul(node, w) for node, w in zip(nodes, weights)]
        values = add(a,add(b,c))
        normal = unit(values[1:4])
        if normal[2] > .80 or values[7] > .026 or values[0] < 50.:
            raise ValueError("F4 fully exposed stone required")
        return values[0], normal


# Piecewise cuts following two opposite fractures across the three beds.
# Heights are removed only from the original crown. Keep the original
# rim, slip plane and buried ledges from LOD0 at both viewing distances.
def _bed(mesh, source, index, level, exposure):
    base = 46*index
    side = index%2
    course = index//2
    rake = (.31,-.43)[side]
    # Keep the cutting planes away from the source ring's corner vertices.
    plane = (-57.7,57.8,-65.8,58.8,-63.9,64.9)[index]
    cuts = (-13.,-5.8,-1.,1.6,6.,13.) if level == 0 else (-6.,.3,6.)
    profile = ((-13.,.3),(-5.8,.1),(-1.,3.45),(1.6,3.85),(6.,1.48),(13.,1.12))
    # Original ten-sided belt has a UV seam and one bottom and top pole.
    points = list(source.points[base:base+46])
    coords = list(source.uv[base:base+46])
    weight = [float(i >= 34) for i in range(46)]
    distance = [p[0]+rake*p[1]-plane for p in points]
    faces = [tuple(n-base for n in f) for f in source.faces[80*index:80*index+80]]
    # Cut only the crown. Fan the new lip vertices to the uncut shoulder
    # below them, so the entire basal mesh and all side contacts survive.
    # Stop the deep cut short of the shoulder. A cut carried all the
    # way across a thin lip can turn a side triangle back into the cap.
    caps = []
    for i in range(34,45):
        points.append(add(mul(points[i],.72),mul(points[45],.28)))
        coords.append(add(mul(coords[i],.72),mul(coords[45],.28)))
        distance.append(.72*distance[i]+.28*distance[45])
        weight[i] = .26
        weight.append(1.)
    for a in range(34,44):
        b = a+12
        caps.extend(((a,b,a+1),(a+1,b,b+1),(b,45,b+1)))
    sides = [list(f) for f in faces if not all(weight[i] for i in f)]
    for cut in cuts:
        split = {}
        def intersection(a,b):
            a,b = sorted((a,b))
            if (a,b) not in split:
                t = (cut-distance[a])/(distance[b]-distance[a])
                split[a,b] = len(points)
                points.append(add(points[a],mul(sub(points[b],points[a]),t)))
                coords.append(add(coords[a],mul(sub(coords[b],coords[a]),t)))
                weight.append(weight[a]+t*(weight[b]-weight[a]))
                distance.append(cut)
            return split[a,b]

        result = []
        for face in caps:
            values = [distance[i] for i in face]
            if not min(values) < cut < max(values):
                result.append(face)
                continue
            halves = ([],[])
            for a,b in zip(face,face[1:]+face[:1]):
                if distance[a] <= cut:
                    halves[0].append(a)
                if distance[a] >= cut:
                    halves[1].append(a)
                if (distance[a]-cut)*(distance[b]-cut) < 0.:
                    n = intersection(a,b)
                    for poly in halves:
                        poly.append(n)
            result.extend(halves)
        caps = result
        for face in sides:
            for j,(a,b) in enumerate(zip(face,face[1:]+face[:1])):
                if (min(a,b),max(a,b)) in split:
                    face.insert(j+1,intersection(a,b))
                    break
    for face in sides:
        start = next(i for i,v in enumerate(face) if not weight[v])
        caps.append(face[start:]+face[:start])
    triangles = [(f[0],f[j],f[j+1]) for f in caps for j in range(1,len(f)-1)]
    for i,(p,d,w) in enumerate(zip(points,distance,weight)):
        fall = profile[0][1] if d<profile[0][0] else profile[-1][1]
        for (a,v),(b,u) in zip(profile,profile[1:]):
            if a<=d<=b:
                fall = v+(u-v)*(d-a)/(b-a)
                break
        drop = fall*(.83+.09*course)+.62*ramp(-14.,22.,p[1]-points[45][1])
        points[i] = (p[0],p[1],p[2]-w*drop)

    # Angle-weight the new faces across each UV seam. Return to the
    # original ground frame on every triangle intersecting the support.
    def key(p):
        return tuple(round(v,7) for v in p)

    normals = {}
    floor = [exposure.ground(exposure.world(p)) for p in points]
    height = [(exposure.world(p)[2]-h)*100. for p,(h,_) in zip(points,floor)]
    edge = set()
    for face in triangles:
        a,b,c = (points[i] for i in face)
        normal = unit(cross(sub(c,a),sub(b,a)))
        if min(height[i] for i in face) <= .10 and max(height[i] for i in face) >= -.10:
            edge.update(key(points[i]) for i in face)
        for i in range(3):
            p,q,r = (points[face[(i+j)%3]] for j in range(3))
            angle = acos(min(1.,max(-1.,dot(unit(sub(q,p)),unit(sub(r,p))))))
            k = key(p)
            normals[k] = add(normals.get(k,(0.,0.,0.)),mul(normal,angle))
    offset = len(mesh.points)
    for i,(p,d) in enumerate(zip(points,distance)):
        normal = unit(normals[key(p)])
        alpha = 0. if key(p) in edge else ramp(.8,6.,height[i])
        if key(p) in edge or height[i] >= 0.:
            ground = exposure.local_normal(floor[i][1])
            normal = unit(add(mul(ground,1.-alpha),mul(normal,alpha)))
        dark = 1.-ramp(1.,6.,abs(d))
        pigment = (.96,.82,1.12)[course]-.27*dark
        color = add(mul(NEUTRAL,pigment),(.018*dark,.003,-.008*dark))
        mesh.v(p,normal,color,alpha,*coords[i])
    mesh.faces.extend(tuple(i+offset for i in face) for face in triangles)


def model(flora, level, exposure):
    if level not in (0,1):
        raise ValueError("Two authored Scarp levels only")
    source = flora.model("Scarp",0)
    if (len(source.points),len(source.faces)) != (276,480):
        raise ValueError("Unexpected Windward Scarp source")
    mesh = flora.Mesh()
    for index in range(6):
        _bed(mesh,source,index,level,exposure)
    return mesh
