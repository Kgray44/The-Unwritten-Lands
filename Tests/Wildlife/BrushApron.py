"""A short outward step after a rear veto on the signed 454 axis.
Original BrushBody motion only. World position, lift and timing stay with
the last admitted 24 Hz route, never a clip or the current camera.
"""
from pathlib import Path
import math
from math import pi, sin
import runpy

here=Path(__file__).resolve().parent
refuge=runpy.run_path(str(here/'BrushRefuge.py'))
run,brush,turn,require=(refuge[k] for k in ('run','brush','turn','require'))
LABEL='BrushApron'
KEY=refuge['KEY']
RATE=refuge['RATE']
ROLES=('LowHold','LowOut','Brake','Attend','LastStep','Recover')
SIZE=refuge['prior']['scale'](KEY)
SPAN=107.-refuge['SHORT']
RAMP=run['ramp']
# Release and replant over the actual .43 second translation.
TIMES={'front_left':(.034,.653),'front_right':(.214,.778),
       'rear_left':(.665,.951),'rear_right':(.682,.974)}


# Wildwood 454, face 219108. Resolve vertical lift in the actual
# outward tangent frame (forward, normal, side in glTF coordinates).
def grade():
    unit,cross=turn['unit'],brush['lib']['art']['cross']
    u,v=-.5908835846268512,.806756834131898
    grade_z=-.02*u+.095*v
    forward=unit((u,v,grade_z))
    normal=unit((.02,-.095,1.))
    return (1.+grade_z**2)**.5,(forward[2],normal[2],cross(normal,forward)[2])


LENGTH,UP=grade()


def set_leg(q,m,paw,shift,pitch,heel):
    add,sub,mul,unit,dot,aim,inv,product,rotate,back=(turn[k] for k in (
        'add','sub','mul','unit','dot','aim','inv','product','rotate','back'))
    top,bend,ankle=('base_'+paw,'bend_'+paw,'heel_'+paw)
    anchor,joint,end,pad,spine=(back(m.bind[k]) for k in (top,bend,ankle,paw,'spine'))
    above=run['turn'](0. if paw.startswith('rear') else pitch)
    origin=add(spine,rotate(above,sub(anchor,spine)))
    orientation=run['turn'](heel)
    goal=add(add(pad,shift),rotate(orientation,sub(end,pad)))
    a,b,axis=sub(joint,anchor),sub(end,joint),sub(goal,origin)
    d,x,y=(math.hypot(*v) for v in (axis,a,b))
    slack=min(x+y-d,d-abs(x-y))
    require(slack>0.,'outside ankle reach '+paw)
    direction=unit(axis)
    # Keep the original elbow side. Both points of the loaded pad
    # follow the same fixed orientation even as the heel unloads.
    neutral=unit(sub(end,anchor))
    pole=sub(a,mul(neutral,dot(neutral,a)))
    bend_axis=unit(sub(pole,mul(direction,dot(direction,pole))))
    depth=(x*x+d*d-y*y)/(2.*d)
    joint_at=add(mul(direction,depth),mul(bend_axis,(x*x-depth*depth)**.5))
    upper,lower=aim(a,joint_at),aim(b,sub(axis,joint_at))
    q[top]=product(inv(above),upper)
    q[bend]=product(inv(upper),lower)
    q[ankle]=product(inv(lower),orientation)
    q[paw]=inv(orientation)
    return slack


def attend(t):
    # The .26 s planted window does not turn the body through the wall.
    # Keep paws planted, tilt one ear and glance back along the flank.
    require(0.<=t<=1.,'invalid wait')
    q=brush['posture'](t,'LowHold')
    f=sin(pi*t)**2
    for joint,angle in [('neck',-.092),('head',-.124),('ear_right',.21)]:
        q[joint]=turn['product'](turn['axis'](1,angle*f),q[joint])
    q['ear_left']=run['turn'](1.36-.245*f)
    return q


def step(m,t,span=SPAN):
    require(0.<=t<=1. and 6.45<=span<=6.75,'unqualified step')
    lift=6.24*t*(1.-t)
    fraction=refuge['smooth'](t)
    unfold=max(0.,(t-.65)/.35)
    q=brush['posture'](unfold,'Rise')
    pitch=-.39*RAMP(.015,.33,t)*(1.-RAMP(.695,1.,t))
    q['spine']=run['turn'](pitch)
    q['neck']=run['turn'](-.48*(1.-refuge['smooth'](unfold))-.72*pitch)
    least=100.
    anchors={}
    for paw,(start,end) in TIMES.items():
        rear=paw.startswith('rear')
        age=max(0.,min(1.,(t-start)/(end-start)))
        motion=refuge['smooth'](age)
        clearance=(1.13 if rear else 1.75)*sin(pi*age)**2
        offset=(motion-fraction)*span
        target=tuple((d-lift*v)/SIZE for d,v in zip((offset*LENGTH,clearance,0.),UP))
        heel=-.135*RAMP(.16,.56,t)*(1.-RAMP(.715,.92,t)) if rear else 0.
        least=min(least,set_leg(q,m,paw,target,pitch,heel))
        if t<=start or t>=end:
            anchors[paw]=0. if t<=start else span
    require(anchors,'all paws released')
    return q,anchors,least


def study():
    m=brush['build']()
    clips=refuge['actions'](m)
    clips['Attend']=attend
    clips['LastStep']=lambda t:step(m,t)[0]
    return brush['lib']['encode'](m,{name:clips[name] for name in ROLES},
                                  LABEL,'BrushCoat','BrushBody',rate=RATE)
