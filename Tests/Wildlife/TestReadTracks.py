"""Independent lens geometry for the signed Wildwood feed plane, no foliage."""
from itertools import product
import math
from TestFeedingMarks import footprint, require
from InstalledWalk import KEY, EVENT


def markers(a, b):
    vertices = list(footprint(KEY, EVENT))
    for x, y, z in vertices[0:364:91]:
        yield x, y, z+a*x+b*y
    # Midpoints of the cambered blade, using both signed edge pairs.
    for i in range(364, 392, 4):
        roots = tuple((v+w)/2 for v, w in zip(vertices[i], vertices[i+2]))
        tips = tuple((v+w)/2 for v, w in zip(vertices[i+1], vertices[i+3]))
        x, y, h = ((v+w)/2 for v, w in zip(roots, tips))
        u, v, w = (t-r for t, r in zip(tips, roots))
        w += u*a+v*b
        normal = (v*(-v*a+u*b)-w*u, -w*v-u*(-v*a+u*b), u*u+v*v)
        k = .024 * math.hypot(u, v, w)/math.hypot(*normal)
        yield x+k*normal[0], y+k*normal[1], h+a*x+b*y+k*normal[2]


def span(points, forward, side, height):
    # Looking at the point 1 cm above the anchor. Focal length cancels.
    r = math.hypot(forward, side)
    z = height-1.
    length = math.hypot(r, z)
    def project(x, y, h):
        along = (x*forward-y*side)/r
        depth = length+(along*r-(h-1.)*z)/length
        return (x*side+y*forward)/(r*depth), (along*z+(h-1.)*r)/(length*depth)
    return tuple(max(v)-min(v) for v in zip(*(project(*p) for p in points)))


def check(a,b):
    points = list(markers(a,b))
    require(len(points) == 11, 'anchors')
    ratios = []
    for start, distance, side, eye in product((269.2,276.5), (60,66,72,78,84),
                                              (-12,-6,0,6,12), (130,150,160,170,190)):
        before = span(points,start,0,eye)
        after = span(points,distance,side,eye)
        ratios.append(tuple(y/x for x,y in zip(before,after)))
    low = tuple(map(min,zip(*ratios)))
    print('lens-only',len(ratios),'minimum gain',low)
    require(low[0]>=1.4 and low[1]>=1.8, 'too little span gain')


if __name__ == '__main__':
    # Live133B terrain. Same 40 x 24 cm difference stencil and heading
    # as TestFeedingMarks. Only the markers lie on the sampled plane.
    check(-.01312191389514, .14286030020873)
