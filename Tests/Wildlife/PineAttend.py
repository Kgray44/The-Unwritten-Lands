"""Two short reactions at the existing first 101 grip. Pose source only."""
import math
import PineHome as home

land=home.land
ROLES=('SpireAttendLeft','SpireAttendRight')
DURATION=.26*(.19+50.*home.SCALE/231.)


def reaction(bind,t,side,pads=home.PADS[0]):
    land.require(0.<=t<=1. and side in (-1,1),'unsigned glance')
    pose,_,_=home.contact(bind,1.,pads)
    # Keep all four loaded contacts, pelvis, chest and centre at the
    # signed station. A brief head check is led by the near pinna.
    scan=math.sin(math.pi*t)**2
    early=math.sin(math.pi*min(1.,t/.71))**2
    late=math.sin(math.pi*max(0.,(t-.20)/.80))**2
    pose['neck']=home.product(home.axis(1,-side*.081*scan),home.axis(2,.074*scan))
    pose['head']=home.product(home.axis(1,-side*.139*scan),home.axis(2,.052*late))
    pose['ear_left']=home.axis(0,-.185*(early if side<0 else late))
    pose['ear_right']=home.axis(0,.185*(early if side>0 else late))
    # The distal brush settles later. Return to the same stance so
    # an interruption cannot accumulate displacement or carry root motion.
    for i in range(12):
        name='tail_base' if not i else f'tail_{i:02d}'
        pose[name]=home.product(home.axis(1,-side*.013*(late if i>3 else scan)),pose[name])
    return pose


def actions(bind,pads=home.PADS[0]):
    return {role:lambda t,s=side:reaction(bind,t,s,pads) for role,side in zip(ROLES,(-1,1))}


def study(model):
    bind=home.esc['binding'](model)
    return land.stage['encode'](model,actions(bind),'PineSquirrel','PineCoat','PineBody',rate=96)
