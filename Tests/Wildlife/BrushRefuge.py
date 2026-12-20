"""One original BrushBody skin for the V10 late-obstruction walk.

No runtime selection or actor authority. Ages in seconds, forward displacement
and host lift in cm. The selected source is for a single known resident and a
24 Hz late stop. Changing the measured leg must not reuse the same clip.
"""
import math
from pathlib import Path
import runpy

here = Path(__file__).resolve().parent
turn = runpy.run_path(str(here/'BrushTurn.py'))
settle = runpy.run_path(str(here/'BrushSettle.py'))
run,field,prior = (settle[k] for k in ('run','field','prior'))
smooth,require = settle['smooth'],settle['require']
brush = run['brush']
RATE = 240
KEY = 2712963596
STOP = (15./24.-.26)/.43
SHORT = 107.*smooth(STOP)
ROLES = (*field['ROLES'],'Duck','LowIn','LowHold','PivotLeft','PivotRight',
         'LowOut','Brake','Retreat')


def step(paw,d,span):
    # The ordinary two contacts collapse to a single bound on a short
    # recut. Anchor both endpoints to the actual distance, never to 107.
    if span>62.:
        dx,z,held = run['foot'](paw,d)
        return dx*span/107.,z,held
    rear = paw.startswith('rear')
    last = .991 if rear else (.984 if paw.endswith('right') else .979)
    first = .053 if rear else .007
    t = d/107.
    if t<=first:
        return -span*t,0.,True
    if t>=last:
        return span*(1.-t),0.,True
    left = run['ramp'](first,first+.067,t)
    right = run['ramp'](last-.034,last,t)
    peak = math.sin(math.pi*(t-first)/(last-first))**2
    h = (1.62+(.9 if rear else .61)*peak)*left*(1.-right)
    dx = -span*t*(1.-left)+span*(1.-t)*right
    dx += (1.81 if rear else .65)*peak*left*(1.-right)*min(1.,span/30.)
    return dx,h,False


def retreat(m,key,t,span):
    require(key in prior['keys'] and 0.<=t<=1. and 3.<=span<=115.01,'outside fitted retry')
    scale = prior['scale'](key)
    d,lift = run['root'](t)
    pose = brush['posture'](0.,'LowHold')
    pitch = -.12*run['ramp'](89.,103.,d)*(1.-run['ramp'](106.,107.,d))
    if span>62.:
        pitch -= .39*run['ramp'](26.,44.,d)*(1.-run['ramp'](52.5,70.,d))
    pose['neck'] = run['turn'](-.48-.72*pitch)
    pose['spine'] = run['turn'](pitch)
    feet = {}
    margin = 100.
    for paw in run['FEET']:
        x,_,z = m.bind[paw]
        dx,dz,held = step(paw,d,span)
        heel = 0.
        if paw.startswith('rear'):
            if span>62.:
                heel = -.32*run['ramp'](0.,4.15,d)*(1.-run['ramp'](58.,90.,d))
                heel *= 1.-.66*run['ramp'](8.,23.,d)*(1.-run['ramp'](30.,48.,d))
            else:
                heel = -.23*run['ramp'](0.,6.,d)*(1.-run['ramp'](7.,38.,d))
        goal = x+dx/scale,z+dz-lift/scale
        margin = min(margin,run['solve'](pose,m.bind,paw,goal,pitch,heel))
        feet[paw] = goal,held
    return pose,feet,margin


def actions(m):
    size = prior['scale'](KEY)
    snapshot = settle['prepare'](m,KEY,STOP,True)
    clips = {role:lambda t,k=role:field['angles'](m,k,t) for role in field['ROLES']}
    clips.update({
        'Duck':lambda t:settle['bridge'](m,t),
        'LowIn':lambda t:run['pose'](m,t,False,size)[0],
        'LowHold':lambda t:brush['posture'](t,'LowHold'),
        'PivotLeft':lambda t:turn['sample'](m,t,-180.)[0],
        'PivotRight':lambda t:turn['sample'](m,t,180.)[0],
        'LowOut':lambda t:run['pose'](m,t,True,size)[0],
        'Brake':lambda t:settle['at'](m,snapshot,.12*t)[0],
        'Retreat':lambda t:retreat(m,KEY,t,SHORT)[0]})
    require(tuple(clips)==ROLES,'incorrect refuge clips')
    return clips


def study():
    m = brush['build']()
    return run['lib']['encode'](m,actions(m),'BrushRefuge','BrushCoat','BrushBody',rate=RATE)
