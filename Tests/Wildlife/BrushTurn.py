"""Original BrushBody pivot, aligned with the grounded V10 heading window.

X nose, Y up, Z lateral (glTF, cm). The clock and turning angle come from
the resident. This clip owns neither displacement nor facing.
"""
from pathlib import Path
import math
import runpy

here = Path(__file__).resolve().parent
run = runpy.run_path(str(here/'BrushRun.py'))
brush = run['brush']
common = runpy.run_path(str(here/'PineEscape.py'))
add,sub,mul,unit,dot,aim,inv,product,axis,require = (
    common[k] for k in ('add','sub','mul','unit','dot','aim','inv','product','axis','require'))
rotate = common['rig']['rotate']
smooth = brush['smooth']
RATE = 240


def back(v):
    return v[0],v[2],v[1]


def knot(progress,sweep,hind):
    # Alternate the support pairs. Endpoints are half steps so both pairs
    # match the LowHold pose exactly at both ends. Limit the reach on an
    # interrupted (smaller) turn with fewer changes of support.
    cells = 2*math.ceil(abs(sweep)/(math.pi/3.))
    x = progress*cells
    cell = int(x+.5)
    rate = sweep/cells
    if (cell%2==0)==hind:
        return cell*rate,0.,True
    a,b = max(0.,cell-.5),min(float(cells),cell+.5)
    fraction = (x-a)/(b-a)
    lower,upper = max(0,cell-1),min(cells,cell+1)
    facing = lower+(upper-lower)*smooth(fraction)
    lift = (.96 if hind else .72)*math.sin(math.pi*fraction)**2
    return facing*rate,lift*min(1.,abs(rate)*3.),False


def support(pose,m,paw,delta,h):
    top,bend,end = (stem+paw for stem in ('base_','bend_','heel_'))
    start,mid,ankle,pad = (back(m.bind[k]) for k in (top,bend,end,paw))
    ab,bc = sub(mid,start),sub(ankle,mid)
    orientation = axis(1,-delta)
    goal = add(rotate(orientation,ankle),(0.,h,0.))
    disp = sub(goal,start)
    d,f,s = (math.hypot(*v) for v in (disp,ab,bc))
    margin = min(f+s-d,d-abs(f-s))
    require(margin>0.,'unreachable '+paw)
    line = unit(disp)
    # Retain the bend side of the actual neutral skeleton.
    neutral = unit(sub(ankle,start))
    pole = sub(ab,mul(neutral,dot(ab,neutral)))
    direction = unit(sub(pole,mul(line,dot(pole,line))))
    length = (d*d+f*f-s*s)/(2.*d)
    elbow = add(mul(line,length),mul(direction,math.sqrt(f*f-length*length)))
    first = aim(ab,elbow)
    last = aim(bc,sub(disp,elbow))
    pose[top] = first
    pose[bend] = product(inv(first),last)
    pose[end] = product(inv(last),orientation)
    pose[paw] = axis(1,0.)
    return margin


def sample(m,t,degrees):
    require(0.<=t<=1. and 0.<abs(degrees)<=180.,'outside planted turn')
    q = brush['posture'](t,'LowHold')
    sweep = math.radians(degrees)
    progress = smooth(t)
    yaw = progress*sweep
    # Briefly orient the head ahead of the shoulders, then return to
    # the low running profile before the first foot of the next bound.
    signal = math.sin(math.pi*t)**2
    q['neck'] = product(axis(1,-.069*sweep*signal),q['neck'])
    q['tail'] = product(axis(1,.048*sweep*signal),q['tail'])
    margin = 100.
    feet = {}
    for foot in run['FEET']:
        name,lift,held = knot(progress,sweep,foot.startswith('rear'))
        margin = min(margin,support(q,m,foot,name-yaw,lift))
        feet[foot] = name,lift,held
    return q,feet,margin,yaw


def study(m):
    return brush['lib']['encode'](m,{
        'PivotLeft':lambda t:sample(m,t,-180.)[0],
        'PivotRight':lambda t:sample(m,t,180.)[0]},
        'BrushRabbit','BrushCoat','BrushBody',rate=RATE)
