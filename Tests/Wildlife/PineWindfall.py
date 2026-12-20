"""Read-only replay of one signed Live133B parent and the recorded Fringe146C controls.
No new population, bark surface, body certification or game inputs.
"""
import csv
import hashlib
import io
import math
import re
import struct
from pathlib import Path

EVENT, PARENT = 9537249463941399647, 876185976927
HASHES = ('22dc23bb97facbdc65c81907c3b8b27b18f2ed8acb1670d281c7118309684db9',
          '93994d97b40232e4a57d90ea19c80d6241baf33c11ba2d225f8d29c1ce304654',
          'eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752',
          '83a4089f043143554df81919f497848a1b7fa63353ddeee469624691b1ead6bf')


def source(path, index):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != HASHES[index]:
        raise ValueError(f'changed control {path.name}')
    return data


def scramble(x):
    x = ((x ^ (x >> 16))*0x7feb352d) & 0xffffffff
    x = ((x ^ (x >> 15))*0x846ca68b) & 0xffffffff
    return x ^ (x >> 16)


def unit(x):
    return (scramble(x) >> 8)/16777216


def identity(parent):
    salt = scramble(0x845b1ddb ^ 204 ^ 0x72a5b8d1)
    k = scramble(salt ^ 0xc8f91e23 ^ 1 << 24 ^ 8 << 8 ^ 6)
    key = scramble(scramble(k ^ (parent & 65535)) ^ ((parent >> 16) & 65535))
    return key, scramble(key ^ scramble(1))


def at(cm, p):
    u, v = ((x+512)/4 for x in p)
    s, t = u % 1, v % 1
    k = int(v)*257+int(u)
    a, b, c = cm[k+258*(s+t > 1)], cm[k+1], cm[k+257]
    dx, dy = (a-c, a-b) if s+t > 1 else (b-a, c-a)
    return .01*(abs(1-s-t)*a+min(s, 1-t)*b+min(t, 1-s)*c), dx/400, dy/400


def move(p, d, length):
    return p[0]+length*d[0], p[1]+length*d[1]


def axis(p, q):
    n = math.dist(p, q)
    return (q[0]-p[0])/n, (q[1]-p[1])/n


def reconstruct(cm, rows):
    # First seven closed discs are centred on LaneAtLip [-.70, .87].
    step = 1.57/7
    f = axis(rows[0][:2], rows[6][:2])
    lip = move(rows[0], f, .70-step*.5)
    z, east, north = at(cm, lip)
    assert abs(rows[0][3]-(z-.25-.23-.018)) < 1e-8
    h = f[0]*east + f[1]*north
    a = math.hypot(1, h)
    b = math.hypot(1, east, north)
    forward = (f[0]/a, f[1]/a)
    side = (-(north*h+f[1])/(a*b), (f[0]+east*h)/(a*b))
    up = (-east/b, -north/b)
    origin = move(move(lip, forward, .26), side, -.99)

    def xy(x, y=0., height=0.):
        return move(move(move(origin, forward, x), side, y), up, height)
    xy.axes = ((forward[0],forward[1],h/a),
               (side[0],side[1],(north*f[0]-east*f[1])/(a*b)),
               (up[0],up[1],1./b))
    xy.z = z+.26*xy.axes[0][2]-.99*xy.axes[1][2]
    return xy


def read(folder, log):
    trees = list(csv.DictReader(io.StringIO(source(folder/'WildwoodMixed.csv', 0).decode())))
    p, = [r for r in trees if int(r['Id']) == PARENT]
    assert p['Form'] == '101' and p['Body'] == '1'
    base = float(p['X']), float(p['Y'])
    records = source(folder/'Wildwood-LiveClaims.txt', 1).decode().splitlines()
    assert list(map(int, records[0].split())) == [3,204,0x54530107,0x845b1ddb,
                                                   0x7a44f0a524e30890,9,477,0x935b84b7db428fe9]
    parts = [r.split() for r in records[1:] if r.strip()]
    rows = [tuple(map(float, r[4:])) for r in parts if int(r[0]) == EVENT]
    assert len(parts) == 477 and len(rows) == 73
    claims = [(float(r[4]),float(r[5]),float(r[6])) for r in parts]
    cm = struct.unpack('<66049i',source(folder/'WildwoodMixedCm.bin',2))
    z = at(cm, base)[0]
    assert abs(z-float(p['Z'])) < 1e-6, (z, p['Z'])
    local = [(float(r['X']),float(r['Y']),float(r['Root'])) for r in trees
             if r['Body'] == '1' and int(r['Id']) != PARENT and
             abs(float(r['X'])-base[0]) < 12 and abs(float(r['Y'])-base[1]) < 12]
    _, visit = source(log,3).split(b'WILDS_UNDERSTORY digest=845b1ddb parents=8922 ')
    assert b'WILDS_SURVEY groups=91 ' in visit
    sites = [(int(k), .01*float(x), .01*float(y)) for k,x,y in re.findall(
        rb'WILDS_SITE kind=(\d+) p=X=([-0-9.]+) Y=([-0-9.]+)', visit)]
    assert len(sites) == 91
    assert sum(k == 6 for k,_,_ in sites) == 38
    closest = min(math.dist(base,(x,y)) for k,x,y in sites if k == 6)
    assert all(math.dist(base,(x,y)) >= {6:28.,8:7.,1:2.4}.get(k,2.) for k,x,y in sites)
    print('parent', base, z, identity(PARENT), 'nearest squirrel', closest)
    return p, base, cm, claims, local, reconstruct(cm, rows)


# Independent check of the ordinary FWildClimb start and reversible exit.
# No generated roots or alternate portal when a branch denies the lane.
STUBS = ((.18,66.4),(2.11,79.6),(4.51,97.9),(.91,113.4),(3.24,130.5),(5.81,144.1))


def wrap(a):
    return math.remainder(a, math.tau)


def clear(p, q):
    (a,z), (b,w) = sorted((p,q),key=lambda v:v[1])
    if not 56 <= z <= w <= 128:
        return False
    da, dz = wrap(b-a), max(1e-6, w-z)
    for t,h in STUBS:
        lo, hi = max(0., (h-16-z)/dz), min(1., (h+16-z)/dz)
        if any(abs(y-h) < 16 and abs(wrap(x-t)) < .61 for x,y in (p,q)):
            return False
        if lo <= hi and abs(wrap(a+.5*(lo+hi)*da-t)) < .61+.5*(hi-lo)*abs(da):
            return False
    return True


def escape(key, a, z, away):
    seed = scramble(key ^ scramble(1))
    best, length = -1e6, 0.
    for i in range(24):
        u, v = [unit(seed ^ scramble(i+n)) for n in (267,127)]
        b, w = wrap(away+wrap(i*2.39996323+u-.5)), 56.+72*v
        gain, rise = math.cos(b-away)-math.cos(a-away), w-z
        merit = 27*gain + .95*rise + 8*u
        step = math.hypot(w-z,17*wrap(b-a))
        if step < 11 or rise < -4 or (rise < 8 and gain < .25) or gain < -.35:
            continue
        if merit > best and clear((a,z),(b,w)):
            best, length = merit, step
    return length


def initial(key, yaw):
    front = wrap(math.tau*unit(key)-yaw)
    for i in range(14):
        a = front + (.39 if i%2 else -.39)*((i+1)//2)
        z = 60+37*unit(key ^ scramble(i+285))
        if clear((a,z),(a,z)) and all(escape(key,a,z,b+math.pi) >= 12
                                      for b in (front,a,a-.78,a+.78)):
            return a,z
    raise ValueError('no reversible start')


def portal(start, bearing):
    for i in range(11):
        a = wrap(bearing+(.19 if i%2 else -.19)*((i+1)//2))
        if clear(start,(a,56)) and clear((a,56),start) and any(
                clear((a,56),(a+r,z)) and clear((a+r,z),(a,56))
                for r in (0.,.48,-.48,.96,-.96) for z in (106.,94.)):
            return a


def margin(p, q, discs):
    dx, dy = q[0]-p[0], q[1]-p[1]
    length = dx*dx+dy*dy
    def gap(u,v,r):
        t = min(1.,max(0.,((u-p[0])*dx+(v-p[1])*dy)/length)) if length else 0.
        return math.hypot(p[0]+dx*t-u,p[1]+dy*t-v)-r
    return min(gap(*part) for part in discs)


def feet(cm, p, f):
    z = at(cm,p)[0]
    fl,fr,hl,hr = [at(cm,move(move(p,f,x),(-f[1],f[0]),y))[0]
                   for x in (.082,-.051) for y in (-.0338,.0338)]
    a, b = (fl+fr-hl-hr)/.266, (fr+hr-fl-hl)/.1352
    nz = 1./math.hypot(1.,a,b)
    residual = max(abs(h-z-a*x-b*y)*nz for h,x,y in zip(
        (fl,fr,hl,hr),(.082,.082,-.051,-.051),(-.0338,.0338,-.0338,.0338)))
    return nz, residual


def approach(src, x, sign=1, radius=.12):
    p, home, cm, claims, local, xy = src
    yaw = math.radians(float(p['Yaw']))
    start = initial(identity(PARENT)[0],yaw)
    # The last dry stride before launching up. The claims remain occupied.
    end = xy(x-sign*.74,-.82)
    low = portal(start,wrap(math.atan2(end[1]-home[1],end[0]-home[0])-yaw))
    if low is None:
        return 'portal'
    begin = move(home,(math.cos(yaw+low),math.sin(yaw+low)),1.26*float(p['Scale']))
    gap = margin(begin,end,claims+local)-radius
    if gap <= 0:
        return 'claim'
    n = math.ceil(math.dist(begin,end)/.24)
    if n < 2 or n > 44 or not 3.15 <= math.dist(home,xy(x,0,.4)) <= 7.55:
        return 'span'
    f = axis(begin,end)
    old = at(cm,begin)[0]
    worst = 0.
    for i in range(n+1):
        a = move(begin, f, i*math.dist(begin,end)/n)
        h = at(cm,a)[0]
        if abs(h-old) > .36*math.dist(begin,end)/n or h <= 1.2:
            return 'slope'
        old = h
        for d in (f,(-f[0],-f[1])):
            nz, error = feet(cm,a,d)
            if nz < .935 or error > .008:
                return 'paw'
            worst = max(worst,error)
    return begin, end, low, gap, worst


def near_wood(header):
    # Only the real 451 trunk/keel and its twelve pegs. Plate and arch
    # end over a metre before the launch sector, no other bodies assumed.
    body = header.split('constexpr void Bole(bool hollow)')[1].split('constexpr std::span')[0]
    raw = body[body.index('Add(hollow'):body.index('// Persisting')]+body.split('else')[-1]
    parts = [tuple(float(n)*.01 for n in row.split(','))
             for row in re.findall(r'Add\(([^)]+)\);',raw.replace('hollow ? 89 : 24','24'))]
    assert len(parts) == 19 and all(len(p) == 7 for p in parts)
    return parts


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def delta(a,b):
    return tuple(x-y for x,y in zip(a,b))


def add(p,d,t):
    return tuple(x+t*y for x,y in zip(p,d))


def gap(a,b,segment,radius):
    # Closed line segments, including the parallel and end-cap cases.
    u,v,w = delta(b,a),delta(segment[3:6],segment),delta(a,segment)
    aa,bb,ab,ac,bc = dot(u,u),dot(v,v),dot(u,v),dot(u,w),dot(v,w)
    det = aa*bb-ab*ab
    s = min(1.,max(0.,(ab*bc-ac*bb)/det)) if det > 1e-18 else 0.
    t = min(1.,max(0.,(ab*s+bc)/bb))
    if aa:
        s = min(1.,max(0.,(ab*t-ac)/aa))
    return math.hypot(*add(add(w,u,s),v,-t))-segment[-1]-radius


def launch(src, wood, x, sign=1, lift=.14, stride=False, radius=.05, returning=False):
    # Replay the tilted local frame with world gravity. Relative to the
    # original dry surface, not the bottom of the visual mesh.
    cm,xy = src[2],src[-1]
    a = (x-sign*.74,-.82)
    p = xy(*a)
    floor = at(cm,p)[0]
    up = tuple(q[2] for q in xy.axes)
    z = .39784-.02056*(x-3.)
    pad = xy(x,-.015,z)
    direction = axis(pad,p) if returning else axis(p,pad)
    nz, residual = feet(cm,p,direction)
    assert nz >= .935 and residual <= .008
    h = floor + .064/nz-xy.z-dot(up,a)
    start = add((*a,0.), up, h)
    # The candidate 3303 crown plane, not a measured world collision hit.
    normal = (.02056,.0848,1.)
    vertical = dot(normal,up)/math.hypot(*normal)
    assert vertical >= .935
    end = add((x,-.015,z),up,.064/vertical)
    if returning:
        start,end = end,start
    best = 100.
    previous = start
    steps = 16
    # Bound maximum curve to chord deviation by sup |f''|/(8*N^2).
    sag = (8*lift+(6*math.dist(start,end) if stride else 0.))/(8*steps*steps)
    for i in range(1,steps+1):
        t = i/steps
        travel = t*t*(3-2*t) if stride else t
        q = add(add(start,delta(end,start),travel),up,4*t*(1-t)*lift)
        best = min(best,min(gap(previous,q,part,radius) for part in wood))
        previous = q
    return best-sag


def test(folder, log, bodies):
    if not __debug__:
        raise RuntimeError("assertions required")
    src = read(folder,log)
    assert identity(PARENT) == (4065573845,2624965040)
    assert identity(PARENT+1) != identity(PARENT)
    assert hashlib.sha256(bodies.replace('\r','').encode()).hexdigest() == '5f19c5cce3d9dad0a31f20a1e10b530d474c235d7a0afea82129b9d91a676677'
    wood = near_wood(bodies)
    begin, end, low, room, error = approach(src,3.225)
    assert abs(low+2.99302699975) < 1e-6 and room > .296 and error < 1e-6
    print('nominal first',begin,'launch',end,'low_rad',low,'disc_gap_m',room)
    # Enclose the full dry leg in the same interval discs used in-engine.
    length = math.dist(begin,end)
    n = math.ceil(length/.24)
    midpoints = [move(begin,axis(begin,end),(i+.5)*length/n) for i in range(n)]
    band = min(margin(q,q,src[3]+src[4]) for q in midpoints)-.12-.5*length/n
    print('covered floor intervals',n,'lower bound m',band)
    assert band > .17
    for x in (3.225-.051,3.225+.082,3.225-.082,3.225+.051):
        for y in (-.015-.0338,-.015+.0338):
            height = .39784-.02056*(x-3)-.0848*(y+.015)
            axis_up = (.02056,.0848,1.)
            a,b = (add((x,y,height),axis_up,h/math.hypot(*axis_up)) for h in (.016,.030))
            assert min(gap(a,b,part,.005) for part in wood) > 0
    assert approach(src,1.5) == 'claim'
    p,b,cm,claims,others,xy = src
    assert approach((p,b,cm,claims+[(*move(begin,axis(begin,end),.5),.01)],others,xy),
                    3.225) == 'claim'
    assert approach(src,3.225,radius=.42) == 'claim'
    # Two extreme catches on the same certified paw rails, with reversed
    # launch heading as an independent check. On each lane solve the
    # returning stance again. Nothing here authorizes new motion.
    prior, ballistic, feet_error, free = [],[],[],[]
    for x in (3.09,3.16,3.225,3.28,3.36):
        assert 3. <= x-.082 and x+.082 <= 3.45
        for sign in (1,-1):
            lane = approach(src,x,sign)
            assert not isinstance(lane,str), (x,sign,lane)
            free.append(lane[-2])
            feet_error.append(lane[-1])
            for returning in (False,True):
                prior.append(launch(src,wood,x,sign,stride=True,returning=returning))
                ballistic.append(launch(src,wood,x,sign,returning=returning))
            # An obstruction crossing the actual 5 cm torso and a larger
            # envelope near touchdown must veto, even on an open slope.
            assert launch(src,wood+[(x,-.3,.455,x,.3,.455,.01)],x,sign) < 0.
            assert launch(src,wood,x,sign,radius=.072) < 0.
    assert min(ballistic) > .018 and min(prior) > .015 and max(feet_error) <= .008
    print('PASS lanes',len(free),'directions',len(ballistic),'min_disc_gap_m',min(free),'max_ground_error_m',max(feet_error),
          'smoothstep_min_m',min(prior),'ballistic_min_m',min(ballistic))
    print('ISOLATED geometry only. No installed body, occupancy or native result.')


if __name__ == '__main__':
    import argparse
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('live133b',type=Path)
    args.add_argument('fringe146c',type=Path)
    args.add_argument('bodies',type=Path)
    a = args.parse_args()
    test(a.live133b,a.fringe146c,a.bodies.read_text(encoding='utf-8'))
