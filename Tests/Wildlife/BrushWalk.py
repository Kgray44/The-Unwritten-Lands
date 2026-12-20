"""Complete private motion at one actual 454 threshold. No actor authority."""
from pathlib import Path
import math
import runpy

here=Path(__file__).resolve().parent
passage=runpy.run_path(str(here/'BrushPass.py'))
guard=runpy.run_path(str(here/'BrushGuard.py'))
brush,settle,run,RATE,require=(passage[k] for k in ('brush','settle','run','RATE','require'))
turn=guard['turn']
smooth=guard['smooth']
LABEL='BrushWalk'
ROLES=(*passage['ROLES'],'EnterFold','BraceLeft','BraceRight','FinishLeft','FinishRight')
# Incoming heading minus the fitted inward direction. Both angles are
# from the horizontal host, applied in the tangent frame on 219108.
ANGLE=.3976110729508977
FOLD=.12
DURATION=FOLD+.26*ANGLE/math.pi


def swivel(t):
    return ANGLE*(1.-run['ramp'](FOLD,DURATION,t*DURATION))


def enter(m,t,angle=ANGLE):
    require(0.<=t<=1. and 0.<angle<.45,'invalid entry pose')
    duration=FOLD+.26*angle/math.pi
    yaw=angle*(1.-run['ramp'](FOLD,duration,t*duration))
    q=settle['bridge'](m,min(1.,t*duration/FOLD))
    # Look down the actual opening while folded. Rotate only the neck
    # and tail above the weight transfer. No second body heading.
    signal=math.sin(math.pi*t)**2
    q['neck']=turn['product'](turn['axis'](1,.41*angle*signal),q['neck'])
    q['tail']=turn['product'](turn['axis'](1,-.16*angle*signal),q['tail'])
    feet={}
    margin=100.
    for paw in run['FEET']:
        rear=paw.startswith('rear')
        start,end=(0.,.50) if rear else (.55,1.)
        f=max(0.,min(1.,(t-start)/(end-start)))
        heading=angle*(1.-smooth(f))
        h=(.78 if rear else .57)*math.sin(math.pi*f)**2
        margin=min(margin,turn['support'](q,m,paw,heading-yaw,h))
        if t<=start or t>=end:
            feet[paw]=heading
    return q,feet,margin,yaw


def study():
    m=brush['build']()
    clips=passage['actions'](m)
    clips['EnterFold']=lambda t:enter(m,t)[0]
    for prefix,act in (('Brace',guard['brace']),('Finish',guard['finish'])):
        for side,deg in (('Left',-180.),('Right',180.)):
            clips[prefix+side]=lambda t,d=deg,f=act:f(m,t,guard['CUT'],d)[0]
    require(tuple(clips)==ROLES,'incomplete gate')
    return brush['lib']['encode'](m,clips,LABEL,'BrushCoat','BrushBody',rate=RATE)
