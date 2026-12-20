"""Pine squirrel. Depart the signed 3303 spruce catch toward the far dry stride.
Centimetres in log axes. Pose clips have no root or authority writes.
"""
import math
import PineLanding as land

add,sub,mul,dot=land.add,land.sub,land.mul,land.dot
smooth,axis,require=land.smooth,land.axis,land.require
PAWS,UP=land.PAWS,land.UP
ROLES=('SpruceSpring','SpruceDrop','DryCatch','ForestReady')
RATE=96
DURATION=(.224,.40,.128,.31)
# Measured 4 m terrain triangle in these log axes, signed Live133B.
DRY=(396.5,-82.,0.)
BED=(0.,0.,1.)
REST=land.frame('WindfallBrace',1.)[0]
FINISH=add(DRY,mul(UP,6.4/dot(UP,BED)))
GRAVITY=mul(UP,-981.)
PUSH,TIME,BRAKE,_=DURATION
RUNUP=PUSH/16.
# Six author keys to compress while keeping the full 5 cm torso clear.
CUSHION_KEYS=6
CUSHION_END=CUSHION_KEYS/RATE
CUSHION=BRAKE*CUSHION_END
# Solve for the launch velocity with constant acceleration during the last
# push and a short braking interval to the final stance on the ground.
# Touchdown starts on the ground plane. Recover the vertical compression
# separately so that the first forepaw cannot reach below the floor.
V0=tuple((d-.5*TIME*(TIME+(CUSHION if i<2 else 0.))*g)/
         (TIME+.5*(RUNUP+(CUSHION if i<2 else 0.)))
         for i,(d,g) in enumerate(zip(sub(FINISH,REST),GRAVITY)))
V1=add(V0,mul(GRAVITY,TIME))
AIR=add(REST,mul(V0,.5*RUNUP))
TOUCH=add(add(AIR,mul(V0,TIME)),mul(GRAVITY,.5*TIME*TIME))
HEADING=math.atan2(V1[1],V1[0])
PATH=(math.cos(HEADING),math.sin(HEADING),0.)
WIDTH=land.cross(BED,PATH)


def coil(t):
    return smooth(.1,.58,t)*(1.-smooth(.58,15./16.,t))


def release(t):
    s=min(1.,t/CUSHION_END)
    return 2.*s-s*s


def frame(role,t):
    require(0.<=t<=1. and role in ROLES,'unknown phase')
    if role==ROLES[0]:
        z=max(0.,16.*t-15.)
        centre=add(add(REST,mul(land.NORMAL,-1.13*coil(t))),mul(V0,.5*RUNUP*z*z))
        return centre,land.FORE,land.SIDE,land.NORMAL
    if role==ROLES[3]:return FINISH,PATH,WIDTH,BED
    if role==ROLES[2]:
        p=add(TOUCH,mul(V1,.5*CUSHION*release(t)))
        rebound=smooth(CUSHION_END,.92,t)
        return (p[0],p[1],p[2]-.5*V1[2]*CUSHION*rebound),PATH,WIDTH,BED
    dt=t*TIME
    centre=add(add(AIR,mul(V0,dt)),mul(GRAVITY,.5*dt*dt))
    k=smooth(.02,.81,t)
    up=land.unit(add(mul(land.NORMAL,1.-k),mul(BED,k)))
    side=land.unit(land.cross(up,(math.cos(k*HEADING),math.sin(k*HEADING),0.)))
    return centre,land.cross(side,up),side,up


def support(pose,at):
    # World point to local skeleton at the rootless clip sample.
    c,f,s,u=pose
    d=sub(at,c)
    return dot(f,d),6.4+dot(u,d),dot(s,d)


def spring(pose,i,home,t):
    at=land.target(pose,home,land.CLEARANCES[i])
    if i>=2:return at
    raise_paw=smooth(.49+.05*i,.93,t)
    return add(at,(.96*raise_paw,2.4*raise_paw,0.))


def brake(pose,i,home,t):
    if i<2:
        at=support(pose,land.attach(TOUCH,PATH,WIDTH,BED,home))
        return add(at,(0.,.06,0.))
    hold=1.-smooth(.04,.46+.06*(i-2),t)
    # The hips compress before the hinds collect under the trunk.
    at=support(pose,land.attach(FINISH,PATH,WIDTH,BED,home))
    return add(at,(-2.3*hold,2.56*hold,0.))


def pose(bind,role,t):
    f=frame(role,t)
    anchors={}
    phase=ROLES.index(role)
    air=math.sin(math.pi*t)**2 if phase==1 else 0.
    sink=(coil(t) if phase==0 else release(t)*(1.-smooth(CUSHION_END,.92,t)) if phase==2 else 0.)
    turn=(smooth(.04,.6,t) if phase==0 else 1.-smooth(.04,.8,t) if phase==1 else 0.)
    bones={}
    slack=100.
    for i,paw in enumerate(PAWS):
        home=bind[paw]
        fore=i<2
        if phase==0:
            at=spring(f,i,home,t)
            fixed=not fore or t<=.49+.05*i
        elif phase==1:
            start=spring(frame(ROLES[0],1.),i,home,1.)
            end=brake(frame(ROLES[2],0.),i,home,0.)
            mix=smooth(0.,1.,t)
            at=add(add(start,mul(sub(end,start),mix)),(air*(.72 if fore else -.78),air*(1.1 if fore else 2.75),0.))
            fixed=False
        elif phase==2:
            at=brake(f,i,home,t)
            fixed=fore or t>=.46+.06*(i-2)
        elif fore:
            # Move one forepaw at a time to the next stride, keeping
            # the other one and both hind feet in purchase.
            old=brake(f,i,home,1.)
            start=.03+i*.43
            u=max(0.,min(1.,(t-start)/.39))
            at=add(old,mul(sub(home,old),smooth(.12,.88,u)))
            at=add(at,(0.,1.05*math.sin(math.pi*u)**2,0.))
            fixed=u==0. or u==1.
        else:
            at,fixed=home,True
        slack=min(slack,land.solve(bones,bind,paw,at,axis(1,0.),0.))
        if fixed:anchors[paw]=land.attach(*f,at)
    bones['neck']=land.esc['product'](axis(1,.28*turn),axis(2,.08*sink-.14*air))
    bones['head']=land.esc['product'](axis(1,.19*turn),axis(2,-.15*turn+.05*air))
    step=0. if phase!=3 else smooth(0.,1.,t)
    if phase==3:
        glance=math.sin(math.pi*t)**2
        bones['head']=land.esc['product'](axis(1,-.22*glance),axis(2,.10*glance))
    prev=0.
    for i in range(12):
        u=(i+.5)/12.
        angle=.29+2.50*u-(.15+1.18*u)*air+.17*u*sink+.065*u*step*math.sin(-2.1*u)
        bones['tail_base' if not i else f'tail_{i:02d}']=axis(2,prev-angle)
        prev=angle
    return bones,anchors,slack


def study(m):
    bind=land.esc['binding'](m)
    motions={k:lambda t,role=k:pose(bind,role,t)[0] for k in ROLES}
    return land.stage['encode'](m,motions,'PineSquirrel','PineCoat','PineBody',rate=RATE)
