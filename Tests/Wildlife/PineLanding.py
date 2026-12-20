"""Original 43-joint squirrel landing study, cm. No root motion or allocation.

Only a signed V6 3303 straight sector is considered. The external trajectory
below belongs to the fixture. It cannot update a live position or grant bark.
"""
from math import atan2, sin, cos, sqrt, pi, hypot
from pathlib import Path
import runpy

esc = runpy.run_path(str(Path(__file__).with_name('PineEscape.py')))
axis, solve, rig, smooth, stage, require = (esc[k] for k in
    ('axis','solve','rig','smooth','stage','require'))
dot, add, sub, mul, cross, unit = (esc[k] for k in ('dot','add','sub','mul','cross','unit'))
PAWS = esc['PAWS']
RATE = 96
ROLES = ('WindfallLeap','WindfallBrace')
# Local frame Z expressed in the tilted 451 basis at the signed launch.
UP = (.0013939852972715213,-.0020752749043765188,.9999968750146484)
GRADE, ACROSS, RAIL = -.02056, -.0848, -1.5
START = (248.5,-82.,0.)
X = 322.5
NORMAL = unit((-GRADE,-ACROSS,1.))
FORE = unit((1.,0.,GRADE))
SIDE = cross(NORMAL,FORE)
BEARING = atan2(RAIL-START[1],X-START[0])
FLIGHT_SECONDS = sqrt(8.*14./981.)
BRACE_SECONDS = .18


def surface(x,y):
    return x,y,39.784+GRADE*(x-300.)+ACROSS*(y-RAIL)


def load(t):
    # Initial flexion, hind contact, then a slower recovery.
    return smooth(0.,.35,t)*(1.-smooth(.41,1.,t))


def frame(role,t):
    """Host centre, forward, transverse, dorsal in the fixed log frame."""
    require(0. <= t <= 1. and role in ROLES,'landing domain')
    launch = add(START,mul(UP,6.4))
    catch = add(surface(X,RAIL),mul(UP,6.4/dot(NORMAL,UP)))
    if role == ROLES[1]:
        # Shoulder/elbow loading. The reference forefeet stay on the rails.
        c = load(t)
        body = add(add(catch,mul(FORE,1.04*c)),mul(NORMAL,-1.15*c))
        return body, FORE, SIDE, NORMAL
    body = add(add(launch,mul(sub(catch,launch),t)),mul(UP,56.*t*(1.-t)))
    k = smooth(.12,.90,t)
    angle = BEARING*(1.-k)
    up = unit((k*NORMAL[0],k*NORMAL[1],1.+k*(NORMAL[2]-1.)))
    side = unit(cross(up,(cos(angle),sin(angle),k*GRADE)))
    return body,cross(side,up),side,up


def attach(body,forward,side,up,p):
    # Rig uses glTF X forward, Y dorsal, Z lateral. Body pivot is 6.4 cm.
    return add(add(add(body,mul(forward,p[0])),mul(side,p[2])),mul(up,p[1]-6.4))


def target(pose, offsets, pad):
    body,fore,side,up = pose
    x,_,y = offsets
    delta = sub(surface(X+x,RAIL+y),body)
    # Different pad offsets on the same surface. These are clip-local
    # corrections for this authored catch, never underfoot ground edits.
    return dot(fore,delta),6.4+dot(up,delta)+pad,dot(side,delta)


CLEARANCES = (.05,.20,.18,.10)


def sample(bind,role,t,clearances=CLEARANCES):
    end = frame(ROLES[1],0.)
    leap = role == ROLES[0]
    active = frame(role,t)
    flight = sin(pi*t)**2 if leap else 0.
    sink = 0. if leap else load(t)
    rear = smooth(.65,1.,t) if leap else 1.-smooth(.07,.43,t)
    pose, anchors = {}, {}
    slack = 100.
    for i,paw in enumerate(PAWS):
        home = bind[paw]
        planted = target(end if leap else active,home,clearances[i])
        reach = smooth(.50,.96,t) if leap else 1.
        at = add(home,mul(sub(planted,home),reach))
        dx = flight*(1.24 if i<2 else -.95)
        lift = flight*(1.38 if i<2 else 1.92)
        if i>=2:
            # Forefeet lead. Bring the hinds under the hips before purchase.
            dx -= .62*rear
            lift += 1.63*rear
        at = add(at,(dx,lift,0.))
        slack = min(slack,solve(pose,bind,paw,at,axis(1,0.),0.))
        if not leap and (i<2 or t>=.43):
            anchors[paw] = attach(*active,at)
    prev = 0.
    for i in range(12):
        u = (i+.5)/12.
        angle = .29+2.50*u-(.15+1.13*u)*flight
        angle += .17*u*sink
        pose['tail_base' if not i else f'tail_{i:02d}'] = axis(2,prev-angle)
        prev = angle
    pose['neck'] = axis(2,.12*flight+.10*sink)
    pose['head'] = axis(2,-.06*sink)
    return pose,anchors,slack


def study(m,clearances=CLEARANCES):
    bind = esc['binding'](m)
    motions = {k:lambda t,role=k:sample(bind,role,t,clearances)[0] for k in ROLES}
    return stage['encode'](m,motions,'PineSquirrel','PineCoat','PineBody',rate=RATE)
