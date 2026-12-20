"""Measure open-ground joint reach independently with the original source solver."""
from math import sin, cos, pi, atan2, dist
from pathlib import Path
import runpy

field=runpy.run_path(str(Path(__file__).with_name('BrushField.py')))
ramp=field['ramp']
mesh=field['brush']['build']()


def reach(t, size, stride, initial, feeding):
    progress=ramp(0,1,t)
    pulse=sin(pi*t)**2
    lift=initial*(1-progress)+(13-initial)*4*t*(1-t)
    feed=feeding*max(0.,1.-lift/13.)*(1-pulse)
    swing=sin(2*pi*t)*pulse
    pitch=-.435*feed+.095*swing
    slack=[]
    for paw in field['run']['FEET']:
        x,_,z=mesh.bind[paw]
        if paw.startswith('rear'):
            push=0. if initial else 1.-ramp(.045,.092,t)
            heel=-.35*ramp(0.,.13,t)*(1-ramp(.26,.56,t))
            x-=stride/size*progress*push+3.35*swing*(1.-push)
            z+=.90*pulse*(1.-push)-lift/size*push
        else:
            right=paw.endswith('right')
            touch=ramp(.959 if right else .954,.988 if right else .985,t)
            heel=-.19*ramp(.8,.956,t)*(1-ramp(.985,1.,t))
            x+=stride/size*(1-progress)*touch-2.65*swing*(1.-touch)
            z+=2.15*pulse*(1-touch)-lift/size*touch
        slack.append(field['run']['solve']({},mesh.bind,paw,(x,z),pitch,heel))
    return min(slack)


def measure():
    worst=float('inf')
    count=0
    for size in (.94,1.,1.06):
        for distance in (18,82,151,180):
            for lift in (0.,6.5,13.):
                for feed in (0.,.5,1.):
                    for frame in range(401):
                        value=reach(frame/400,size,distance,lift,feed)
                        worst=min(worst,value)
                        count+=1
    print(f'poses={count} reach_margin_cm={worst:.6f}')


def pivot(t, size, stride, yaw, duration, grade, cross):
    # Reconstruct the turn on a single sloping face. Work in the current
    # orthonormal bed frame. The starting heel may be off-axis.
    def dot(a,b):
        return sum(x*y for x,y in zip(a,b))
    def unit(x,y,z):
        n=(x*x+y*y+z*z)**.5
        return x/n,y/n,z/n
    def axes(angle):
        u,v=cos(angle),sin(angle)
        x=unit(u,v,u*grade+v*cross)
        a,b,c=unit(-grade,-cross,1.)
        return x,(b*x[2]-c*x[1],c*x[0]-a*x[2],a*x[1]-b*x[0]),(a,b,c)
    old=axes(0.)
    current=axes(yaw*ramp(0.,.15,t*duration))
    step=stride*ramp(0.,1.,t)
    lift=52.*t*(1.-t)
    dx=step*cos(yaw)
    dy=step*sin(yaw)
    shift=(dx,dy,dx*grade+dy*cross+lift)
    push=1.-ramp(.045,.092,t)
    heel=-.35*ramp(0.,.13,t)
    swing=sin(2*pi*t)*sin(pi*t)**2
    worst=float('inf')
    planted=0.
    prior=0.
    for paw in ('rear_left','rear_right'):
        x,y,_=mesh.bind[paw]
        target=tuple(x*a+y*b for a,b in zip(*old[:2]))
        wish=tuple(dot(axis,tuple(p-q/size for p,q in zip(target,shift))) for axis in current)
        tuck=(x-3.35*swing,y,.90*sin(pi*t)**2)
        u,v,h=[q*push+p*(1.-push) for p,q in zip(tuck,wish)]
        a,b,c=mesh.bind['base_'+paw]
        d,e,f=mesh.bind['heel_'+paw]
        foot=field['run']['rotated']((d-x,f),heel)
        side=e-b
        dz=h+foot[1]-c
        lateral=side+v-y
        z=-(dz*dz+lateral*lateral-side*side)**.5
        roll=atan2(lateral,-dz)-atan2(side,-z)
        pose={}
        worst=min(worst,field['run']['solve'](pose,mesh.bind,paw,(u,z+c-foot[1]),0.,heel))
        # Recompose the original link lengths and both lateral offsets.
        knee=mesh.bind['bend_'+paw]
        first,mid=[2*atan2(pose[k+paw][2],pose[k+paw][3]) for k in ('base_','bend_')]
        m,n=field['run']['rotated']((knee[0]-a,knee[2]-c),first)
        j,k=field['run']['rotated']((d-knee[0],f-knee[2]),first+mid)
        yy,zz=field['run']['rotated']((side,n+k),roll)
        result=a+m+j-foot[0],b+yy+y-e,c+zz-foot[1]
        assert dist(result,(u,v,h))<1.e-8
        if push==1.:
            planted=max(planted,dist(result,wish)*size)
            prior=max(prior,dist((tuck[0]-step/size,y,tuck[2]-lift/size),wish)*size)
    return worst,planted,prior


def turns():
    cases=[pivot(i/1000.,size,d,angle*pi/180.,duration,g,c)
           for size in (.94,1.06) for d in (82.,180.) for duration in (.24,.46)
           for angle in (-179.,-134.,-45.,0.,45.,134.,179.)
           for g,c in ((0.,0.),(.16,-.22),(-.16,.22)) for i in range(93)]
    margin,error,before=zip(*cases)
    print(f'turns={len(cases)} reach_margin_cm={min(margin):.6f} push_error_cm={max(before):.5f}->{max(error):.6f}')


if __name__=='__main__':
    measure()
    turns()
