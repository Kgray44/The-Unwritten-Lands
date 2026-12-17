"""Hand-combed locks on the Wanderer's portrait, in head-local centimetres.

Each guide lists ribbon width and Catmull-Rom points from buried root to tip.
Edit the part, temple and nape guides independently of material/weather controls.
Requires only Python's standard library, including in the UE authoring process.
"""
from math import cos, sin, pi, sqrt
from random import Random


# Keep the swept fringe above the brows, then split it into a few lighter
# pieces that turn towards the fuller side of the cut.
PART = (
    (.21, (-3,1,16.2), (-1.3,-.6,17.7), (.9,-2.4,17.4), (2.2,-4.6,16),
     (2,-6.5,14.3), (1.1,-7.6,13)),
    (.32, (1,-1,15.6), (-1.8,2.1,17.5), (-4.4,3.4,16.8), (-6.8,3,15.7),
     (-9,2.3,14), (-10.9,2.4,11.9)),
    (.68, (4,-2,14.7), (9,-4,13.2), (11.7,-2.9,10.8), (12.9,.4,9.9),
     (12.2,3.8,9.8), (10.4,6.4,9.5), (8.2,8.8,10.3)),
    (.47, (7,-4,12), (10.6,-4.7,10.6), (12.2,-3.2,9.1), (13,.5,8.7),
     (12.3,3.5,8.8), (11.1,5.9,8.1), (9.8,7.1,6.8)),
    (.35, (9.4,-4,10.8), (11.8,-3.6,9.2), (12.8,-.9,8.4),
     (12.2,2.3,8.2), (11.2,4.8,8.6), (9.4,6.7,8.5)),
    (.49, (8,-4.3,11.3), (9,-5.7,10.4), (8.3,-6.7,9),
     (7.4,-7.1,7.7), (7.9,-6.2,6.2), (7.8,-6.5,5.2)),
    (.52, (-1,-2,16.1), (2,.6,17.5), (5,3.7,15.8), (6.5,6,13.9),
     (7.4,7.4,12), (7.6,8.8,10.7), (6.4,9.8,9.9)),
    (.39, (4,-2.6,14), (7,-1.2,14.9), (10.2,.3,12.9),
     (12,3.1,11.7), (10.9,6.1,10.8), (8.2,8.8,10.8)),
)


# Positive Y is the heavier side. The opposite side is tucked closer to
# the ear. The front wisps fall away from the eye and turn back at the jaw.
TEMPLE = (
    (.82, (8,5.8,10), (9.2,7.8,7.5), (8.4,8.1,4.8), (7.6,7.5,2.7),
     (7.9,7.3,.4), (8.6,7.7,-2), (8.1,7.4,-4.6), (7.1,6.5,-6.1)),
    (.36, (8,7.1,8.2), (9.2,6.9,6.6), (8.7,6.7,4.5),
     (8.3,6.8,2.1), (8.5,6.4,-.5), (9.2,6.4,-2), (9.1,5.7,-4.3)),
    (1.10, (4.4,7.2,12.4), (6.1,9.9,10.1), (6.3,10.4,7.2),
     (6.8,9.9,4.9), (6.9,9,2), (6.2,9,-.6), (5.7,9.4,-2.9), (6.6,8.3,-5.5)),
    (.65, (6.5,7.7,10), (7.5,9.6,7.6), (7.2,9.8,5.4),
     (7.7,8.6,3.5), (7.4,8.3,1.5), (6.2,9.3,.1), (5.3,9.1,-2.1)),
    (.79, (1.8,8.7,13), (2.1,11.4,10.2), (3.2,11.9,7.7), (4.4,11.5,5.3),
     (4.6,10.5,2.7), (4.1,10.9,.4), (4.6,10.8,-2.1), (5.8,9.7,-4.5)),
    (1.03, (-2,7.9,13.5), (-1.4,11.7,10.9), (-.9,12.4,8.2), (-.7,12,5.5),
     (.5,11.5,3.1), (1.5,11.8,.8), (1.9,11.3,-1.9), (1.2,9.7,-4.9)),
    (.55, (1.8,10,10), (3,11.8,8.2), (2.6,12.1,5.7),
     (2.1,11.7,3.4), (2.5,11.1,1), (3.6,10.7,-1.4), (3.2,9.5,-4.4)),
)


NAPE = (
    (.89, (-1.8,8.3,12.4), (-4.5,10.4,10), (-5.6,10.7,7), (-5,10.3,4.5),
     (-3.3,10.8,2.3), (-3.8,10.5,-.5), (-4.7,9.5,-2.8), (-4,8.7,-5.3)),
    (.59, (-7,5.4,11.5), (-8.5,8,9.6), (-8,8.9,7), (-7.3,9.3,4),
     (-8.4,8.1,1.3), (-8.1,7.4,-1.1), (-6.5,7.9,-3.6), (-6.7,7.4,-5.1)),
    (.92, (-6,4.6,13.1), (-9.9,5.4,11.5), (-11,6,8.4), (-10.1,6.5,5.6),
     (-9.6,6.1,2.3), (-10,4.8,.2), (-9.6,4.5,-2.5), (-8.2,5.2,-4.8)),
    (.86, (-6.2,1.7,13.4), (-10.7,3.8,11.6), (-12.2,4,8.1), (-11.7,3,5),
     (-11.1,3.6,2), (-10.7,3.9,-.4), (-9.1,2.6,-2.4), (-8.5,1.7,-4.3)),
    (.64, (-8.8,-.9,11.7), (-12.3,.5,9.6), (-13.3,1.3,7.1), (-12.4,1.5,4),
     (-11.6,.5,1.5), (-10.8,-.1,-.6), (-9.4,.5,-2.5), (-7.8,2,-4.8)),
)


def _add(a, b, weight=1.):
    return tuple(x+weight*y for x, y in zip(a, b))


def _dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def _unit(v):
    size = sqrt(_dot(v, v))
    return tuple(k/size for k in v)


def _cross(a, b):
    x, y, z = a
    l, m, n = b
    return y*n-z*m, z*l-x*n, x*m-y*l


def _sample(points, t):
    u = t*(len(points)-1)
    i = min(int(u), len(points)-2)
    s = u-i
    return tuple(b+.5*s*(c-a+s*((2*a-5*b+4*c-d)+s*(3*(b-c)+d-a)))
                 for a, b, c, d in zip(points[max(0, i-1)], points[i],
                                       points[i+1], points[min(i+2, len(points)-1)]))


def _frames(path, tucked=False):
    """Transport the comb direction over the crown without flipping at a curl."""
    previous = None
    for j, (x, y, z) in enumerate(path):
        tangent = _unit(_add(path[min(j+1, len(path)-1)], path[max(j-1, 0)], -1))
        radial = _unit((x/12, y/10, (z-5)/11))
        if tucked:
            # The underlayer turns towards the cheek below the ear.
            radial = _unit(_add(radial, (1., 0., 0.), 1.3))
        across = _unit(_cross(tangent, radial))
        if previous is not None:
            carried = _unit(_add(previous, tangent, -_dot(previous, tangent)))
            across = _unit(_add(carried, across, .55))
        previous = across
        yield across, _cross(across, tangent)


# Interior portions of the original, opaque bob texture in 2048 atlas pixels.
# Their vertical grain follows a strand from root to tip.
PATCHES = ((84, 180, 124, 400), (109, 194, 605, 892),
           (391, 528, 635, 897), (685, 788, 636, 888))


def _lock(data, guide, width, rng, child, crown, *, laid=False, tucked=False, feather=False):
    segments = (len(guide)-1)*(3 if child == 0 else 2)
    if laid:
        # More samples on the long upper arcs prevent a polygonal skyline.
        segments += len(guide)-1
    columns = 4 if child == 0 else (3 if child == 1 else 2)
    end = 1. if child == 0 else rng.uniform(.76, 1.)
    path = [_sample(guide, end*j/segments) for j in range(segments+1)]
    phase = rng.uniform(-pi, pi)
    fork = rng.uniform(-1, 1) * (.12, .72, 1.14, 1.32)[child]
    if crown:
        # The fringe lies almost flat on the brow. Fine strands should
        # break its outline without reading as two solid bands.
        fork *= .50
        width *= .54 if guide[0][0] > 3 else .64
    rise = (.05, .30, .57, .91)[child] * rng.uniform(.63, 1.21)
    width *= (1, rng.uniform(.29, .46), rng.uniform(.11, .18), rng.uniform(.067, .11))[child]
    if laid:
        rise *= .31
        fork *= .65
    if "_bundles" in data:
        data["_bundles"].append((len(data["vertices"]),segments,columns,tucked,crown,child,width))
    centers = []
    for j, (across, normal) in enumerate(_frames(path, tucked)):
        t = j/segments
        spread = sin(1.92*t)
        loose = fork*spread + (.055+.052*child)*sin(phase+t*8)*sin(pi*t)
        lift = rise*sin(2.5*t)+.08*sin(6*t+phase)*sin(pi*t)
        if crown:
            lift *= .68
            # Set the ends nearest the crown into the underlying sweep.
            lift -= .66*min(1., max(0., (path[j][2]-12.)/4.))*t**2
        centers.append(_add(_add(path[j], across, loose), normal, lift))

    left, right, start, stop = rng.choice(PATCHES)
    extent = max(2.5, width*22.)
    u = rng.uniform(left+extent*.5, right-extent*.5)
    for j, (across, normal) in enumerate(_frames(centers, tucked)):
        t = j/segments
        # Leave a small nonzero width on the end to preserve tangent quality.
        taper = (.54+.46*sin(min(1, t*2.5)*pi*.5))*(1.-.966*t**2.55)
        if tucked:
            power = 3.35 if feather else 5.
            taper = (.50+.5*sin(min(1, t*2.5)*pi*.5))*(1.-.96*t**power)
        half = width*taper*.5
        for i in range(columns):
            s = 2.*i/(columns-1)-1
            k = len(data["vertices"])
            p = _add(_add(centers[j], across, s*half), normal, .34*half*(1-s*s))
            data["vertices"].append(p)
            data["normals"].append(_unit(_add(normal, across, .68*s)))
            weight = t**(2.7 if crown else 1.95)
            if tucked:
                # Short underlayers move less than free tendrils over them.
                weight *= .42
            data["colors"].append((1, 0, 1, weight))
            data["uv"].append(((u+.5*s*extent*(.55+.45*taper))/2048,
                               (1024+start+t*(stop-start))/2048))
            if j and i:
                data["faces"].extend(((k-columns-1, k-1, k-columns), (k-columns, k-1, k)))


def append_locks(data):
    """Add deterministic geometry to a fresh PortraitMesh dict in place."""
    _cut(data, PART, False)


def _cut(data, part, smooth_crown):
    rng = Random(481509)
    for index, (width, *guide) in enumerate(part):
        for child in range(4):
            _lock(data, guide, width, rng, child, True,
                  laid=smooth_crown and index in (0, 1, 6))
    for side in (1, -1):
        for index, (width, *guide) in enumerate(TEMPLE + NAPE):
            if side < 0:
                # Less volume over the tucked ear. Offset the curls so the
                # outline stays asymmetric from the back as well as the front.
                def tuck(x, y, z):
                    tucked = min(1., max(0., (y-6)/4))
                    below = min(1., max(0., (6-z)/9))
                    return (x*(1-.11*tucked) + .34*sin(z*.65+index),
                            -y + 1.68*tucked - .21*cos(z*.54+index),
                            z + below*(.54+.78*sin(index*2.43)))
                guide = [tuck(*p) for p in guide]
                # Bury the roots on this thinner side of the part.
                x, y, z = guide[0]
                guide[0] = (.88*x, .88*y, 5+.88*(z-5))
                if index < 2:
                    guide[0] = (5.1+.7*index, -6.4, 10.1-.3*index)
                elif index == 4:
                    guide[0] = (1.8, -6., 11.7)
            # Leave room for the eight-degree head pitch over the high collar.
            if index >= len(TEMPLE):
                guide = [(x, y, z+.95*max(0., min(1., -z/4.))) for x, y, z in guide]
            for child in range(4):
                _lock(data, guide, width, rng, child, False)


# Wider crown stems follow the skull rather than arcing out above the part.
# Several lower strands cross the temple at different heights.
_SWEEP = (
    (.48, (-3,1,16.2), (-1.6,-.25,17.1), (.35,-1.7,16.87), (1.8,-3.5,16.02),
     (2.6,-5.2,14.7), (2.1,-6.8,13.1), (1.2,-7.6,11.3)),
    (.55, (1,-1,15.6), (-1.8,1.6,17.15), (-4.4,3,16.47), (-6.8,3.4,15.25),
     (-9,2.7,13.8), (-10.9,2.4,11.9)),
    *PART[2:6],
    (.74, (-1,-2,16.1), (1.6,.2,16.58), (4.3,3.2,15.57), (6.5,5.5,13.8),
     (7.1,7.4,11.9), (7.7,8.4,10.3), (6.5,9.8,8.6)),
    PART[7],
)


def append_windward(data, feather=False):
    """Alternative to append_locks. Use on the fresh, unlayered portrait."""
    _cut(data, _SWEEP, True)
    rng = Random(24113)
    wisps = Random(5141)
    for side in (1, -1):
        # The short edge of the original bob exposes the far inside of the
        # cut beneath each ear. Overlap layers from the jaw to the nape.
        for i in range(6):
            s = i/5
            y = 5.52+3.78*s - (.13*s if side < 0 else 0.)
            x = 4.5-2.35*s
            tip = -5.20+.39*sin(2.7*i+.5*side)
            guide = [(3.-1.7*s, 6.2+.6*s, 6.7+.24*i),
                     (4.3-1.7*s, 7.4+1.9*s, 3.65),
                     (x+.75, y+1.05, 1.25),
                     (x+.3, y+.53, -.79),
                     (x-.21, y+.12, -2.46),
                     (x-.07, y-.32, -3.65),
                     (x+.71, y-.72+.23*cos(i*3.), tip)]
            guide = [(a, b*side, c) for a, b, c in guide]
            width = (2.0 if feather else 1.84)-.17*cos(i*2.)
            _lock(data, guide, width, rng, 0, False, tucked=True, feather=feather)
            if i in (1, 3, 5):
                _lock(data, guide, .74, rng, 1, False, tucked=True, feather=feather)
            if feather:
                # Slightly longer and independently mobile sections soften
                # the ends. Keep the roots beneath the previous ear cover.
                for k in range(2):
                    reach = wisps.uniform(.32, 1.08)
                    bend = wisps.uniform(-.22, .4)
                    layer = []
                    for j, (px, py, pz) in enumerate(guide):
                        t = j/(len(guide)-1)
                        layer.append((px+.34*sin(2.7*t)+bend*t,
                                      py+side*(.55*sin(2.9*t)+.33*k*t),
                                      pz-reach*t**3))
                    _lock(data, layer, .26 if k else .38, wisps, 0, False, tucked=True, feather=True)


def append_briar(data):
    """Softer jaw and temple ends with longer, fine secondary locks."""
    append_windward(data, feather=True)
    rng = Random(72972)
    for side in (-1, 1):
        for i, (width, *guide) in enumerate(TEMPLE):
            # Angle loose wisps out then fold them in toward the jaw.
            for k in range(3):
                depth = rng.uniform(.12, .64)
                twist = rng.uniform(-.5, .5)
                length = rng.uniform(-.48, .58)
                path = []
                for j, (x, y, z) in enumerate(guide):
                    t = j/(len(guide)-1)
                    along = sin(pi*t)
                    inset = min(1., max(0., (y-6)/4)) if side < 0 else 0.
                    px = x*(1-.11*inset)+twist*t+.22*along
                    py = y-1.68*inset+depth*along+.31*t
                    pz = z-length*t**3+.52*inset*t
                    if j == 0:
                        px *= .8
                        py *= .76
                        pz = 5+.78*(pz-5)
                    path.append((px, side*py, pz))
                _lock(data, path, .38+.16*width, rng, 2 if k else 1, False)


def _comb(x,y,z):
    """Draw the high, tucked side inward to a curved temple silhouette."""
    def fade(lo,hi,t):
        a = min(1.,max(0.,(t-lo)/(hi-lo)))
        return a*a*(3.-2.*a)

    # Ease the outer curls over the temple. The innermost hair must
    # stay put, with room for the Linden material's damp inward motion.
    limit = max(7.55,9.25-.078*max(0.,z-6.)**2-.043*max(0.,x-1.6)**2)
    outside = max(0.,-y-limit)
    height = fade(1.,5.,z)*(1.-fade(12.,14.,z))
    forward = fade(-8.,-2.,x)*(1.-fade(6.8,8.5,x))
    return y+.47*forward*height*outside**2/(outside+.38)


def append_rowan(data):
    """Fit a new set of locks over the unchanged base, with no extra cards."""
    start = len(data["vertices"])
    append_briar(data)
    for i in range(start,len(data["vertices"])):
        x,y,z = data["vertices"][i]
        tucked = _comb(x,y,z)
        if tucked==y:
            continue
        # Inverse transpose of (x,comb(x,y,z),z) at this point. Preserve
        # the authored roundness across each ribbon as the arc turns.
        h = .0001
        dx = (_comb(x+h,y,z)-_comb(x-h,y,z))/(2*h)
        dy = (_comb(x,y+h,z)-_comb(x,y-h,z))/(2*h)
        dz = (_comb(x,y,z+h)-_comb(x,y,z-h))/(2*h)
        assert dy>.30
        a,b,c = data["normals"][i]
        data["vertices"][i] = (x,tucked,z)
        data["normals"][i] = _unit((a-dx*b/dy,b/dy,c-dz*b/dy))


def append_ash(data):
    """Break up heavy points around the jaw, on top of the Rowan cut.

    Distances in centimetres. Keep the fitted hair above the ear unchanged,
    including the swept fringe. A short fork is combed into each exposed
    clump. At its root, it inherits the centerline, motion and UV patch.
    """
    assert "_bundles" not in data
    data["_bundles"] = []
    append_rowan(data)
    bundles = data.pop("_bundles")
    rng = Random(952824)
    verts = data["vertices"]
    for root, rows, cols, tucked, crown, child, width in bundles:
        if crown or child>1 or width<.24:
            continue
        tip = root+rows*cols
        if verts[tip][2]>-3.15 or verts[tip][0]<-5.5:
            continue
        # The lower 2-3 cm turn gently in at the ends. Thin the supporting
        # ribbon before it comes to a point, leaving the ear cover intact.
        count = 5 if tucked else 4
        bend = rng.uniform(-.32,.25)
        rise = min(.38, width*.23)*rng.uniform(.45,1.)
        original, path, edge, weights, tex = [], [], [], [], []
        for j in range(count+1):
            k = tip-(count-j)*cols
            a,b = verts[k],verts[k+cols-1]
            center = _add(a,_add(b,a,-1.),.5)
            direction = _unit(_add(b,a,-1.))
            t = j/count
            ease = t*t*(3.-2.*t)
            # Keep the overlap below each ear. Only taper the support
            # once the ribbon is below the underside of the original bob.
            coverage = min(1.,max(0.,(-center[2]-4.15)*1.6)) if tucked else 1.
            shape = 1.-(.59 if width>.7 else .31)*ease*coverage
            turn = _add((.14,-.17 if a[1]>0. else .17,rise), direction, bend)
            p = _add(center,turn,t*t*coverage)
            original.append(center)
            path.append(p)
            edge.append(direction)
            weights.append(data["colors"][k][3])
            tex.append(_add(data["uv"][k],_add(data["uv"][k+cols-1],data["uv"][k],-1),.5))
            if j:
                for i in range(k,k+cols):
                    verts[i] = _add(p,_add(verts[i],center,-1),shape)
        # Transport the authored round cross-section into the new tangent
        # frame. Do not leave the supporting ribbon lit in the old direction
        # underneath a moving fork.
        for j in range(1,count+1):
            k = tip-(count-j)*cols
            lo,hi = j-1,min(j+1,count)
            old = _unit(_cross(edge[j],_add(original[hi],original[lo],-1.)))
            new = _unit(_cross(edge[j],_add(path[hi],path[lo],-1.)))
            if old==new:
                continue
            old_tangent = _cross(old,edge[j])
            new_tangent = _cross(new,edge[j])
            for i in range(k,k+cols):
                n = data["normals"][i]
                rotated = _add(n,_add(new,old,-1.),_dot(old,n))
                rotated = _add(rotated,_add(new_tangent,old_tangent,-1.),_dot(old_tangent,n))
                data["normals"][i] = _unit(rotated)
        if width<.4:
            continue
        for sign in (-1.,1.):
            length = rng.uniform(.22,.84)
            part = rng.uniform(.16,.38)
            curl = rng.uniform(-.22,.09)
            # Sample between guide rows. No new texture, bone or spring.
            steps = 8
            line, samples = [], []
            for i in range(steps+1):
                t = i/steps
                spread = sign*(part*sin(t*2.12)+curl*t*t)
                across = _unit(_sample(edge,t))
                p = _add(_sample(path,t),across,spread)
                line.append(_add(p,(.055,sign*.05,-length),t*t))
                z = t*count
                j = min(int(z),count-1)
                w = weights[j]+(z-j)*(weights[j+1]-weights[j])
                samples.append((across,w,_sample(tex,t)))
            for i,(across,weight,(u,v)) in enumerate(samples):
                t = i/steps
                tangent = _unit(_add(line[min(i+1,steps)],line[max(i-1,0)],-1.))
                normal = _unit(_cross(across,tangent))
                axis = _unit(_cross(tangent,normal))
                half = (.059 if tucked else .046)*(1.-.936*t**1.58)
                k = len(verts)
                for s in (-1.,1.):
                    verts.append(_add(line[i],axis,half*s))
                    data["normals"].append(normal)
                    data["colors"].append((1,0,1,weight))
                    data["uv"].append((u+s/2048,v))
                if i:
                    data["faces"].extend(((k-2,k,k-1),(k-1,k,k+1)))


def append_elm(data):
    """Lay the upper locks against the same curved surface for lighting only.

    Keep the authored cross-section on the loose tips and inner layers.
    Fade toward an ellipsoid over the upper temples so adjacent cards no
    longer shade as isolated cylinders. Guard against reversing a curl.
    """
    start = len(data["vertices"])
    append_ash(data)

    def fade(a,b,v):
        t = max(0.,min(1.,(v-a)/(b-a)))
        return t*t*(3.-2.*t)

    for i in range(start,len(data["vertices"])):
        x,y,z = data["vertices"][i]
        side = fade(3.8,8.6,abs(y))*fade(-7.,-1.,x)
        band = fade(.5,5.,z)*(1.-fade(12.5,15.6,z))
        if not (side and band):
            continue
        normal = data["normals"][i]
        scalp = _unit((x/144.,y/100.,(z-5.)/121.))
        blend = .54*side*band*fade(.10,.55,_dot(normal,scalp))
        if blend:
            data["normals"][i] = _unit(_add(normal,_add(scalp,normal,-1.),blend))

def _sweep_front(x,y,z):
    """Bring the leading edge of the bob back toward the forehead in cm."""
    def ease(t):
        t = min(1.,max(0.,t))
        return t*t*(3.-2.*t)

    part = 1.-ease((abs(y)-2.75)/5.75)
    height = ease((z-6.2)/1.6)*(1.-ease((z-11.7)/4.1))
    return x-1.30*ease((x-8.)/5.)*part*height


def append_wren(data):
    """Sweep both layers together without changing UVs or spring weights."""
    append_ash(data)
    h = .0001
    for i,(x,y,z) in enumerate(data["vertices"]):
        if not data["colors"][i][0]:
            continue
        fit = _sweep_front(x,y,z)
        if fit==x:
            continue
        # Inverse transpose of (fit(x,y,z), y, z). The bob and each
        # overlaid lock keep their own curved cross-section normals.
        dx = (_sweep_front(x+h,y,z)-_sweep_front(x-h,y,z))/(2*h)
        dy = (_sweep_front(x,y+h,z)-_sweep_front(x,y-h,z))/(2*h)
        dz = (_sweep_front(x,y,z+h)-_sweep_front(x,y,z-h))/(2*h)
        assert dx>.60
        a,b,c = data["normals"][i]
        data["vertices"][i] = (fit,y,z)
        data["normals"][i] = _unit((a/dx,b-a*dy/dx,c-a*dz/dx))
