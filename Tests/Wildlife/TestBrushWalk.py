"""CPU-only replay of the packed Wildwood original body."""
from pathlib import Path
import math
import sys

import BrushWalk as w
import BrushWalkImport as trial
import BrushGuardImport as guard_trial
import RefugeGrade as grade
from RefugeGrade import np

a=trial.apron
require=w.require


def unpack():
    raw=w.study()
    audit=trial.Walk(raw)
    skin=grade.Body(audit.src)
    curves={name:(keys,mat) for name,keys,mat in a['angles']['decode'](raw)}
    def pose(name,t):
        return a['prior']['evaluate'](*curves[name],audit.src[-1],t)
    return audit,skin,curves,pose


def same(audit,curves,data,package,label,skip=()):
    src=package['checked'](label,data)
    require(src[4:]==audit.src[4:],'different skeleton')
    for name,keys,_ in a['angles']['decode'](data):
        if name not in skip:
            require(curves[name][0]==keys,'changed '+name)


def yaw(angle):
    c,s=math.cos(angle),math.sin(angle)
    return np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])


def envelope(frame):
    fixed,_,_,edges,limits=frame
    vertical=fixed[:2]-(fixed[:2]@grade.UP)[:,None]*fixed[2]/fixed[2,2]
    normals=np.vstack((fixed[2],-fixed[2],fixed[1],-fixed[1],-fixed[0],fixed[0],edges,
                       vertical[0],-vertical[0],vertical[1],-vertical[1]))
    margins=np.array([0.,50.,24.,24.,87.,75.,*limits,75.,87.,24.,24.])
    norms=np.linalg.norm(normals,axis=1)
    def check(cloud):
        return ((cloud@normals.T).min(axis=0)+margins)/norms
    return check


def approach(frame,audit,skin,curves,pose):
    m=w.brush['build']()
    fixed,_,length,_,_=frame
    origin=-fixed[0]*55.*length+grade.UP*.12
    margin=envelope(frame)
    # Normalize time over .12 s fold plus the actual .0329065 s pivot.
    # Maximum angular speed is unchanged from a full .26 second pivot,
    # but normalized angle acceleration can exceed 6*pi. Reserve for
    # that acceleration at each vertex, including the lead boundary.
    allowance=grade.bounds(audit.src,'PivotLeft',curves['EnterFold'][0],skin.reach,length)
    acceleration=6.*w.ANGLE*(w.DURATION/(w.DURATION-w.FOLD))**2
    extra=max(0.,acceleration-6.*math.pi)
    # Use a bounding sphere covering the whole articulated chain at any pose.
    paths={}
    for name,point in audit.src[5].items():
        parent=audit.src[4].get(name)
        paths[name]=0. if not parent else paths[parent]+math.dist(point,audit.src[5][parent])
    radius=max(paths[k]+skin.reach[k] for k in paths)
    allowance+=extra*radius/(8.*w.RATE**2)
    lead=w.FOLD/w.DURATION
    require(w.DURATION<.26 and grade.SIZE<1. and 0.<lead<1.,'unexpected root bounds')
    low=side=100.
    slide=rigid=0.
    samples=4*w.RATE
    for i in range(samples+1):
        t=i/samples
        _,feet,_,angle=w.enter(m,t)
        require(len(feet)>=2 and abs(angle-w.swivel(t))<1.e-9,'no supporting pair')
        local=pose('EnterFold',t)
        basis=yaw(angle)@fixed
        cloud=skin.vertices(local)@basis+origin
        bound=max(allowance[max(0,(i-1)//4)],allowance[min(w.RATE-1,i//4)])
        error=.001+(bound-.001)/16.
        clearance=margin(cloud)-error
        low=min(low,clearance[0])
        side=min(side,min(clearance[1:]))
        for paw,heading in feet.items():
            xyz,axes=local[paw]
            for toe in (0.,1.6):
                neutral=(np.array(m.bind[paw])+[toe,0.,0.])*grade.SIZE
                target=neutral@yaw(heading)@fixed
                current=(np.array(xyz)+toe*np.array(axes[0]))*grade.SIZE@basis
                slide=max(slide,math.dist(target,current))
                rigid=max(rigid,math.dist(target,neutral@basis))
    print('EnterFold mm rigid fitted floor other',*(10.*v for v in (rigid,slide,low,side)))
    require(slide<.01 and rigid>1. and min(low,side)>.09,'threshold contact')
    reach=min(w.enter(m,i/317.,angle)[2] for angle in (.25,.37,w.ANGLE,.409,.425)
              for i in range(318))
    print('held-out slack mm',reach*10.)
    require(reach>.8,'overextended limb')


def verify(offers,terrain):
    audit,skin,curves,pose=unpack()
    same(audit,curves,w.passage['study'](),trial.review,'BrushPass')
    same(audit,curves,w.guard['study'](),guard_trial.review,'BrushGuard',('LowOut',))
    approach(grade.support(offers,terrain),audit,skin,curves,pose)
    for role,t,frame in trial.review['frames'](trial.LABEL,audit.src):
        audit.frame(role,t,frame)
    print('joins',len(audit.joins)+3,audit.complete(pose,audit.src[-1]))


if __name__=='__main__':
    verify(*map(Path,sys.argv[1:]))
