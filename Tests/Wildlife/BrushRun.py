"""In-memory BrushBody study for a centred, aligned 107 cm V10 low leg.

Uses the existing root timing. Never drives the resident. No authoring,
loading maps or changing ordinary animals. XYZ below is sagittal X,Z in
centimetres plus the untouched lateral dimension of the original skeleton.
"""
import math
from pathlib import Path
import runpy

brush = runpy.run_path(str(Path(__file__).with_name('BrushBody.py')))
lib = brush['lib']
require = lib['require']
FEET = ('front_left','front_right','rear_left','rear_right')
SPAN = 107.
DURATION = .43
RATE = 240


def ramp(a,b,x):
    return brush['smooth'](max(0.,min(1.,(x-a)/(b-a))))


def root(t):
    return SPAN*brush['smooth'](t), 1.56*4.*t*(1.-t)


def intervals(paw):
    # Root distance on level support, start, release and fixed offset
    # from the starting foot. The hind feet load together. The front
    # pads take the first landing separately before hind compression.
    if paw.startswith('rear'):
        return ((0.,4.15,0.),(50.,57.35,53.5),(104.5,SPAN,SPAN))
    offset = .9 if paw.endswith('right') else 0.
    return ((0.,.36+.14*offset,0.),(46.5+offset,51.4+offset,47.05+offset),
            (105.85+.38*offset,SPAN,SPAN))


def foot(paw,d):
    rear = paw.startswith('rear')
    contacts = intervals(paw)
    for a,b,target in contacts:
        if a<=d<=b:
            return target-d,0.,True
    for (_,a,x),(b,_,y) in zip(contacts,contacts[1:]):
        if a<d<b:
            left = ramp(a,a+(3. if rear else 5.),d)
            right = ramp(b-(4. if rear else 2.2),b,d)
            phase = (d-a)/(b-a)
            cycle = math.sin(math.pi*phase)**2
            tuck = (3.4 if rear else .9)*cycle
            shift = (x-d)*(1.-left) + (y-d)*right + tuck*left*(1.-right)
            lift = (1.8+(2.25 if rear else 1.4)*cycle)*left*(1.-right)
            return shift,lift,False
    raise ValueError('outside locomotion leg')


def angle(v):
    return math.atan2(v[1],v[0])


def rotated(v,r):
    c,s = math.cos(r),math.sin(r)
    return (c*v[0]-s*v[1],s*v[0]+c*v[1])


def turn(r):
    return 0.,0.,math.sin(r*.5),math.cos(r*.5)


def solve(pose,bind,paw,target,pitch,heel):
    """Two exact planar links with the original elbow side and rigid paw."""
    top,knee,ankle = (k+paw for k in ('base_','bend_','heel_'))
    def delta(a,b):
        return bind[a][0]-bind[b][0], bind[a][2]-bind[b][2]
    A,B = delta(knee,top),delta(ankle,knee)
    L,R = math.hypot(*A),math.hypot(*B)
    lean = 0. if paw.startswith('rear') else pitch
    offset = delta(top,'spine')
    dx,dz = rotated(offset,lean)
    fx,fz = rotated(delta(ankle,paw),heel)
    x = target[0]+fx-bind['spine'][0]-dx
    z = target[1]+fz-bind['spine'][2]-dz
    length = math.hypot(x,z)
    margin = min(length-abs(L-R),L+R-length)
    require(margin>0.,f'unreachable {paw} {target} margin {margin:.4f}')
    bend = math.copysign(math.acos((length*length-L*L-R*R)/(2.*L*R)),angle(B)-angle(A))
    first = angle((x,z))-math.atan2(R*math.sin(bend),L+R*math.cos(bend))
    second = first+bend
    u,v = first-angle(A),second-angle(B)
    pose[top] = turn(u-lean)
    pose[knee] = turn(v-u)
    pose[ankle] = turn(heel-v)
    pose[paw] = turn(-heel)
    return margin


def pose(m,t,leaving=False,size=1.):
    require(.94<=size<=1.06 and 0.<=t<=1.,'outside established rabbit scale or phase')
    d,h = root(t)
    # The actor remains the sole source of translation and lift. Fold the
    # forequarters for braking. Counter-rotate the head to keep it clear.
    pitch = -.39*ramp(26.,44.,d)*(1.-ramp(52.5,70.,d))
    pitch -= .12*ramp(89.,103.,d)*(1.-ramp(106.,107.,d))
    unfold = max(0.,(t-.65)/.35) if leaving else 0.
    angles = brush['posture'](unfold,'Rise')
    angles['spine'] = turn(pitch)
    angles['neck'] = turn(-.48*(1.-brush['smooth'](unfold))-.72*pitch)
    targets = {}
    slack = 100.
    for paw in FEET:
        x,_,z = m.bind[paw]
        shift,zpad,planted = foot(paw,d)
        heel = 0.
        if paw.startswith('rear'):
            heel = -.32*ramp(0.,4.15,d)*(1.-ramp(58.,90.,d))
            heel *= 1.-.66*ramp(8.,23.,d)*(1.-ramp(30.,48.,d))
        target = x+shift/size,z+zpad-h/size
        slack = min(slack,solve(angles,m.bind,paw,target,pitch,heel))
        targets[paw] = target,planted
    return angles,targets,slack


def study(m,size=1.):
    return lib['encode'](m,{'LowIn':lambda t:pose(m,t,False,size)[0],'LowOut':lambda t:pose(m,t,True,size)[0]},
                         'BrushRabbit','BrushCoat','BrushBody',rate=RATE)
