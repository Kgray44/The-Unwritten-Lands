"""Return to one surveyed 101 from the far 3303 dry stride. All units cm.
No population, physics, placement, import or root motion. The animal turns
on fixed feet before the ordinary Bound. Only this clip knows that heading.
"""
import math
import PineSpring as spring

land=spring.land
esc=land.esc
PAWS=land.PAWS
require,axis,smooth=land.require,land.axis,land.smooth
product,rotate=esc['product'],land.rig['rotate']
ROLES=('BankTurn','Bound','SpireCatch')
SECONDS=(.52,.16,.29)
TURN=-1.5414320217451003
SCALE=1.00665260242249
PORTAL=2.8864262120194435


def angle(t):
    # Accelerate gently. A foot's landing is aimed halfway to its next
    # lift, with both feet of the other diagonal bearing the load.
    return TURN*(t-.37*math.sin(math.tau*t)/math.tau)


def swing(i,t):
    phase=0 if i in (1,2) else 1
    beat=min(7,int(8*t))
    k=beat if beat%2==phase else beat-1
    if k<0:return 0.,0.
    start=0. if k<2 else angle((k-.5)/8.)
    finish=TURN if k>=6 else angle((k+1.5)/8.)
    u=max(0.,min(1.,8.*t-k-(.045 if i<2 else 0.)))
    yaw=start+(finish-start)*smooth(.12,.83,u)
    lift=1.45*math.sin(math.pi*min(1.,u/.93))**2
    return yaw,lift


def pivot(bind,t):
    bones,_,_=esc['animal'](bind,'Bound',0.)
    yaw=angle(t)
    planted={}
    slack=math.inf
    for i,paw in enumerate(PAWS):
        turn,lift=swing(i,t)
        orientation=axis(1,yaw-turn)
        at=land.add(rotate(orientation,bind[paw]),(0.,lift,0.))
        slack=min(slack,land.solve(bones,bind,paw,at,orientation,0.))
        if lift<1.e-8:
            planted[paw]=turn
    offset=math.sin(math.pi*t)**2
    bones['head']=product(axis(1,.29*offset),axis(2,.07*offset))
    bones['neck']=axis(1,.25*offset)
    for i in range(12):
        name='tail_base' if not i else f'tail_{i:02d}'
        bones[name]=product(axis(1,-offset*(.32 if not i else .012)),bones[name])
    return bones,planted,slack


# Authored against four Spire lower meshes. Keep the carrier as well
# as rendered bark clear. Do not swap grips during a catch.
SADDLE=(.355,.69,.30,1.77)
PADS=((.355,.69,.61,1.88),(.51,.65,.76,1.54),(.020,.05,.78,1.),(2.31,.55,2.54,.81))


def contact(bind,t,pads):
    bones,targets,slack=esc['animal'](bind,'Catch',t,16.*SCALE)
    for i,paw in enumerate(PAWS):
        u=smooth(.48,.95,t)
        inside=1.2 if i==0 and pads in (*PADS[:2],SADDLE) else 0.
        local=land.add(targets[paw],(0.,u*pads[i],u*inside))
        orientation=axis(0,bind[paw][2]/(16.*SCALE)*smooth(0.,1.,t))
        slack=min(slack,land.solve(bones,bind,paw,local,orientation,0.))
    return bones,{},slack


def poses(bind,name,t,pads):
    require(0.<=t<=1. and name in ROLES,'outside clip')
    if name==ROLES[0]:return pivot(bind,t)
    if name==ROLES[1]:return esc['animal'](bind,'Bound',t)
    return contact(bind,t,pads)


def actions(bind,tier):
    require(type(tier) is int and 0<=tier<len(PADS),'unsigned contact tier')
    return {n:lambda t,n=n:poses(bind,n,t,PADS[tier])[0] for n in ROLES}


def study(m,tier):
    return land.stage['encode'](m,actions(esc['binding'](m),tier),'PineSquirrel','PineCoat','PineBody',rate=96)
