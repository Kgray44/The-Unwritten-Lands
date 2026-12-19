"""Low, ragged, rooted moss for inherited Moss grants. Rigid at all tiers."""
from math import cos, sin, tau
from ValeGeometry import (Mesh, LEAF, FERTILE, UP, add, along, bead, mix, mul,
                          noise, ray, right, shaft, strip)


def margin(a):
    # Creeping lobes with one more exposed, shorter, windward edge.
    return (13.85+3.84*cos(2.*a+.73)+1.58*sin(3.*a)+1.04*cos(6.*a)+1.07*sin(9.*a-.65)+
            .82*cos(13.*a+.4)+.82*sin(21.*a)+.59*cos(32.*a+.18)+.44*sin(45.*a))


def top(a, t):
    x, y, _ = ray(a, margin(a)*t)
    light = .51+.23*sin(x*.61+y*.19)+.16*cos(y*.89-x*.28)+.088*sin(x*1.29-y*.95)
    z = (.82+2.36*light)*(1.-.985*t**4)
    return (x, y, z), light


def pad(m):
    # A deeply buried skirt hides the seam at a slope break.
    # Clockwise rings give UE upward faces.
    n = (104, 56, 32, 18)[m.lod]
    steps = (10, 6, 4, 3)[m.lod]
    p, light = top(0., 0.)
    def tint(v):
        return mix((.056, .089, .026), (.239, .315, .058), v)
    last = [m.vertex(p, UP, tint(light), 0., .5, 0., LEAF)]
    for k in range(1, steps+2):
        row = []
        for j in range(n+1):
            a = -tau*(j%n)/n
            t = min(k/steps, 1.)
            p, light = top(a, t)
            # Segments converge at the centre. Fade angular pigment
            # differences there so the growth rings do not form spokes.
            grain = 1.+min(1., t*t*2.6)*(.50*noise(5355, k, j%n)-.27)
            pigment = mul(tint(light), (1.-.39*t**4)*grain)
            normal = (.11*sin(p[0]), .12*cos(p[1]), 1.)
            if k==steps:
                normal = ray(a, .67, 1.)
            if k>steps:
                p = ray(a, margin(a)*.95, -8.)
                normal = ray(a, 1., -.1)
                pigment = (.065, .042, .022)
                m.buried.append(len(m.points))
            row.append(m.vertex(p, normal, pigment, 0., j/n, k/(steps+1), LEAF))
        m.join(last, row)
        last = row


def tuft(m, i, a, t):
    # All sprays begin inside the continuous pad. The short overlapping
    # fronds and occasional amber capsules are progressively shed.
    p, light = top(a, t)
    base = (p[0], p[1], -.64)
    m.marker("frond", base, 0.)
    if m.lod>=2 or (m.lod==1 and i%2==0):
        return
    b = a+noise(5360, i, 1)*1.36-.68
    crown = add(p, ray(b, .66, .42+.57*noise(5360, i, 2)))
    pigment = mix((.071, .137, .043), (.268, .351, .089), light)
    # Lower stem passes through the mat, then bends along the light field.
    strip(m, [base, crown, add(crown, ray(b, .88, .48))], [.085, .19, 0.],
          right(b), pigment, [0.]*3, LEAF, 2 if m.lod==0 else 1)
    for k in range(4 if m.lod==0 else 2):
        turn = b+(1. if k%2 else -1.)*(1.42-.23*k)
        q = mix(crown, add(crown, ray(b, .88, .48)), k*.18)
        r = .64+.63*noise(5361, i, k)
        strip(m, [q, add(q, ray(turn, .47*r, .45)), add(q, ray(turn, r, .27))],
              [.052, .19, 0.], right(turn), mul(pigment, .89+.33*light), [0.]*3, LEAF, 1)
    if i%15==2 and not m.lod:
        joint = add(crown, ray(b, .86, 2.1))
        end = add(joint, ray(b, .42, .59))
        shaft(m, [crown, joint, end], .036, (.245, .094, .026), [0.]*3, .72, 3)
        bead(m, end, ray(b, .39, .21), .106, (.319, .159, .036), 0., FERTILE, 5)


def model(lod):
    m = Mesh(lod)
    pad(m)
    for i in range(196):
        a = i*2.399963229728653+.4*noise(5357, i, 1)
        t = .86*noise(5357, i, 2)**.39
        tuft(m, i, a, t)
    return m
