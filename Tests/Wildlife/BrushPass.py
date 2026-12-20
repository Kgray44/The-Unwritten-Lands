"""Complete 454 study for the single installed Wildwood floor.
Never choose a movement or change the current resident. Anchor authored
paw contacts to the inclined ground while the root follows host vertical.
"""
from pathlib import Path
import runpy

a=runpy.run_path(str(Path(__file__).with_name('BrushApron.py')))
run,refuge,brush,require,KEY,RATE,SIZE=(a[k] for k in (
    'run','refuge','brush','require','KEY','RATE','SIZE'))
settle=refuge['settle']
LABEL='BrushPass'
ROLES=(*refuge['ROLES'],'Attend','LastStep')
LEGS=('LowIn','LowOut','Retreat','Brake')


# Include both sampled keys around an authored contact transition.
# Linear blending across a raised key otherwise moves the foot early.
def bracket(distance):
    lo,hi=0,RATE
    while hi-lo>1:
        i=(lo+hi)//2
        if run['root'](i/RATE)[0]<distance:
            lo=i
        else:
            hi=i
    return run['root'](lo/RATE)[0],run['root'](hi/RATE)[0]


def contact_windows(paw):
    return tuple((bracket(left)[0],bracket(right)[1],station)
                 for left,right,station in run['intervals'](paw))


WINDOWS={paw:contact_windows(paw) for paw in run['FEET']}


def pad(paw,d):
    contacts=WINDOWS[paw]
    for start,end,station in contacts:
        if start<=d<=end:
            return station-d,0.
    original=run['intervals'](paw)
    for i,((_,start,_),(end,_,_)) in enumerate(zip(contacts,contacts[1:])):
        if start<d<end:
            # Preserve the original mid-flight trajectory.
            # Phase in the launch/landing over at most 6 cm. Work in
            # station space until the paw is released.
            if d<start+6.:
                before=original[i][1]
                ref=d-(start-before)*(1.-run['ramp'](start,start+6.,d))
            elif d>end-6.:
                after=original[i+1][0]
                ref=d+(after-end)*run['ramp'](end-6.,end,d)
            else:
                ref=d
            dx,dz,_=run['foot'](paw,ref)
            return dx+(ref-d),dz
    raise ValueError('unmeasured foot phase')


def brake(m):
    sample=settle['prepare'](m,KEY,refuge['STOP'],True)
    _,feet,_,size,lift=sample
    for paw in feet:
        dx,dz=pad(paw,refuge['SHORT'])
        x0,_,z0=m.bind[paw]
        feet[paw]=((x0+dx/size,z0+dz-lift/size),False)
    return sample


def pose(m,role,t,stop):
    require(role in LEGS and 0.<=t<=1.,'unmeasured leg')
    if role=='Brake':
        q,feet,_,lift=settle['at'](m,stop,.12*t)
    else:
        if role=='Retreat':
            q,feet,_=refuge['retreat'](m,KEY,t,refuge['SHORT'])
        else:
            q,feet,_=run['pose'](m,t,role=='LowOut',SIZE)
        lift=run['root'](t)[1]
    # Retain the authored stride and heel roll, including staggered
    # landings. Only resolve the planar goal into the slope basis.
    pitch=settle['angle'](q['spine'])
    length=a['LENGTH']
    u,v,w=a['UP']
    if role in ('LowIn','Retreat'):
        u,w=-u,-w
    minimum=100.
    for paw,goal in feet.items():
        x,z=goal if role=='Brake' else goal[0]
        x0,_,z0=m.bind[paw]
        if role!='Brake':
            dx,dz=pad(paw,run['root'](t)[0])
            scale=refuge['SHORT']/107. if role=='Retreat' else 1.
            x,z=x0+dx*scale/SIZE,z0+dz-lift/SIZE
        heel=-settle['angle'](q[paw])
        delta=((x-x0)*length-u*lift/SIZE,z-z0+(1.-v)*lift/SIZE,-w*lift/SIZE)
        minimum=min(minimum,a['set_leg'](q,m,paw,delta,pitch,heel))
    return q,minimum


def actions(m):
    stop=brake(m)
    clips=refuge['actions'](m)
    for role in LEGS:
        clips[role]=lambda t,k=role:pose(m,k,t,stop)[0]
    clips.update(Attend=a['attend'],LastStep=lambda t:a['step'](m,t)[0])
    require(tuple(clips)==ROLES,'incomplete motion')
    return clips


def study():
    m=brush['build']()
    return brush['lib']['encode'](m,actions(m),LABEL,'BrushCoat','BrushBody',rate=RATE)
