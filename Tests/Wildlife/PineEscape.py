"""Skeletal trial for curved grips and the recorded Wildwood escape distances.

Rootless normalized clips. X nose, Y dorsal, Z lateral in glTF. Lengths in
cm for the solver. No import, writes, resident queries or world movement.
"""
import math
from pathlib import Path
import runpy

HERE=Path(__file__).resolve().parent
transfer=runpy.run_path(str(HERE/'PineTransfer.py'))
reader=transfer['reviewer']
stage,rig,art,require=(reader[k] for k in ('stage','rig','art','require'))
add,sub,mul,cross,unit=(art[k] for k in ('add','sub','mul','cross','unit'))
dot=rig['dot']
smooth=transfer['smooth']
sin,cos,pi=math.sin,math.cos,math.pi
PAWS=('front_left','front_right','rear_left','rear_right')
CLIPS=('BarkDown','Drop','Bound','Catch','BarkUp')
# Measured horizontal distances in Fringe146C, visit 2. The two trunk
# bases, normals and absolute support heights are absent from the log.
LEGS=(('Drop',math.hypot(91.625,56.947),14.,.290),
      ('Bound',math.hypot(47.219,22.858),8.,.160),
      ('Bound',math.hypot(19.286,9.337),8.,.160),
      ('Catch',math.hypot(88.111,58.747),14.,.290))


def axis(i,value):
    return tuple(sin(.5*value) if k==i else 0. for k in range(3))+(cos(.5*value),)


def product(p,q):
    a,b=p[:3],q[:3]
    return add(add(mul(a,q[3]),mul(b,p[3])),cross(a,b))+(p[3]*q[3]-dot(a,b),)


def inv(q):
    return (-q[0],-q[1],-q[2],q[3])


def aim(a,b):
    a,b=unit(a),unit(b)
    return unit(cross(a,b)+(1.+dot(a,b),))


def solve(pose,bind,paw,at,orientation,reverse):
    """Keep both bone lengths exact and choose the knee on the bind side."""
    side=paw.split('_')[1]
    hind=paw.startswith('rear')
    upper=('hip_' if hind else 'shoulder_')+side
    middle=('knee_' if hind else 'elbow_')+side
    end=('hock_' if hind else 'wrist_')+side
    a=bind[upper]
    ab=sub(bind[middle],a)
    bc=sub(bind[end],bind[middle])
    goal=sub(at,rig['rotate'](orientation,sub(bind[paw],bind[end])))
    delta=sub(goal,a)
    d=math.hypot(*delta)
    first,second=math.hypot(*ab),math.hypot(*bc)
    require(abs(first-second)<d<first+second,'unreachable '+paw+' '+str((d,first+second)))
    line=unit(delta)
    # A fixed anatomical pole avoids a sudden knee flip at the reach apex.
    pole=(1. if hind else -1.,0.,.18 if side=='right' else -.18)
    bend=unit(sub(pole,mul(line,dot(line,pole))))
    u=(first*first+d*d-second*second)/(2.*d)
    elbow=add(mul(line,u),mul(bend,math.sqrt(first*first-u*u)))
    proximal=aim(ab,elbow)
    distal=aim(bc,sub(delta,elbow))
    pose[upper]=proximal
    pose[middle]=product(inv(proximal),distal)
    pose[end]=product(inv(distal),orientation)
    pose[paw]=axis(1,(1. if side=='left' else -1.)*reverse*pi) if hind else axis(1,0.)
    return first+second-d


def step(t):
    # The same normalized stationary turn interval and smooth travel as
    # Bark::Sample. This study starts already facing along the shaft.
    return 16.*smooth(.26,1.,t)


def lock(distance,offset):
    # Alternate diagonal pairs. One pair carries the load through the
    # entire swing. Freeze the contact in shaft coordinates until release.
    x=distance/4.+offset
    cycle=math.floor(x)
    u=x-cycle
    a,b=max(.28,offset-cycle),min(.72,4.+offset-cycle)
    phase=max(0.,min(1.,(u-a)/(b-a)))
    lo,hi=max(0.,4.*(cycle-offset)),min(16.,4.*(cycle+1.-offset))
    # Lift before travel and stop before planting. The staggered initial
    # and terminal half-strides start and finish on all four supports.
    fixed=lo+(hi-lo)*smooth(.12,.88,phase)
    return fixed,1.32*sin(pi*phase)**2


def animal(bind,name,t,radius=16.):
    require(name in CLIPS and 0.<=t<=1. and 14.<=radius<=18.,'outside trial')
    bark=name in ('BarkDown','BarkUp')
    down=name=='BarkDown'
    travel=step(t) if bark else 0.
    along=smooth(0.,1.,t)
    effort=0. if bark else 4.*t*(1.-t)
    grip=1. if bark else 1.-along if name=='Drop' else along if name=='Catch' else 0.
    reverse=1. if down else 1.-smooth(.18,.78,t) if name=='Drop' else 0.
    poses={}
    targets={}
    margin=100.
    for j,paw in enumerate(PAWS):
        x,_,y=bind[paw]
        arc=y/radius
        at,lift=lock(travel,.5 if j in (0,3) else 0.) if bark else (0.,0.)
        if not bark:
            # Reach with the forefeet then collect at landing.
            lift=effort*(1.35 if j<2 else 1.82)
            x+=effort*((1.55 if j<2 else -.87)-.92*sin(2*pi*t))
        pad=(x+at-travel,grip*radius*(cos(arc)-1.)+lift,
             y+grip*(radius*sin(arc)-y))
        orientation=axis(0,arc*grip)
        targets[paw]=pad
        margin=min(margin,solve(poses,bind,paw,pad,orientation,reverse))
    # Counterbalance without driving the body from the tail. Keep a sharper
    # curl on release and capture until the full animal clears the bole.
    prev=0.
    for i in range(12):
        u=(i+.5)/12.
        droop=effort*(1.-grip)
        angle=.29+2.50*u-(.15+1.13*u)*droop+.065*u*sin(2.*pi*t-2.1*u)
        poses['tail_base' if not i else f'tail_{i:02d}']=axis(2,prev-angle)
        prev=angle
    poses['neck']=axis(2,.13*effort)
    return poses,targets,margin


def binding(m):
    return {k:(x,z,y) for k,(x,y,z) in m.bind.items()}


def motion(m,radius=16.):
    bind=binding(m)
    return {name:lambda t,k=name:animal(bind,k,t,radius)[0] for name in CLIPS}


def study(m):
    return stage['encode'](m,motion(m),'PineSquirrel','PineCoat','PineBody',rate=96)
