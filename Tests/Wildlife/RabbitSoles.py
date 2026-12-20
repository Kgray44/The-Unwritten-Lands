"""Independent skin and floor replay for the ordinary native BrushBody, cm.
Read the actual GLB, no editor, project, population or save writes.
"""
import hashlib
import json
import math
from pathlib import Path
import re
import sys
import os

for var in ('OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS'):
    os.environ[var]='1'

import numpy as np
import BrushWeights as weights
import BrushBody

LIMBS=('front_left','front_right','rear_left','rear_right')


def ease(a,b,x):
    t=np.clip((x-a)/(b-a),0.,1.)
    return t*t*(3.-2.*t)


def mix(k):
    k=(k^(k>>16))*0x7feb352d&0xffffffff
    k=(k^(k>>15))*0x846ca68b&0xffffffff
    return k^(k>>16)


def seed(member):
    return (mix(member)>>8)/16777216.


def times(rotation,v):
    return np.einsum('nij,nj->ni',rotation,np.broadcast_to(v,(len(rotation),3)))


def rotateZ(angle):
    a=np.tile(np.eye(3),(len(angle),1,1))
    a[:,0,0]=a[:,1,1]=np.cos(angle)
    a[:,0,1]=-np.sin(angle)
    a[:,1,0]=np.sin(angle)
    return a


def align(a,b):
    # Minimal rotation of the solved chain to the planted heel.
    c=np.cross(a,b)
    k=np.zeros((len(a),3,3))
    for i in range(3):
        k[:,i,(i+1)%3]=-c[:,(i+2)%3]
        k[:,(i+1)%3,i]=c[:,(i+2)%3]
    den=np.linalg.norm(a,axis=1)*np.linalg.norm(b,axis=1)
    return np.eye(3)+k/den[:,None,None]+(k@k)/(den*(den+(a*b).sum(axis=1)))[:,None,None]


def xyz(z,y):
    return np.column_stack([z.real,np.broadcast_to(y,z.shape),z.imag])


def eligible(age,member,anchor,prior,delta,turn,n,initial):
    return ((initial<=0.) & (age>=0.) & (age<=.20) & (member==prior) &
            np.all(np.abs(anchor-delta)<=.03,axis=-1) &
            np.all(np.abs(turn)<=.001,axis=-1) & (n>.98))


def remember(tree,leg,t,p,yaw,lift,weight):
    start=leg[3]
    src=tree.frame(start[None,:],np.array([leg[5]]))[0]
    live=tree.frame(p,yaw)
    delta=np.column_stack([start-p,tree.at(start)-tree.at(p)-lift])
    rel=live@src.T
    v=np.stack([(rel[:,(i+2)%3,(i+1)%3]-rel[:,(i+1)%3,(i+2)%3]) for i in range(3)],axis=1)
    angle=np.arccos(np.clip((np.trace(rel,axis1=1,axis2=2)-1.)*.5,-1.,1.))
    n=v/np.maximum(np.linalg.norm(v,axis=1),1.e-14)[:,None]
    mat=np.zeros_like(rel)
    for i in range(3):
        mat[:,i,(i+1)%3]=-n[:,(i+2)%3]
        mat[:,(i+1)%3,i]=n[:,(i+2)%3]
    a=angle*weight
    return times(live,delta),rel,np.eye(3)+np.sin(a)[:,None,None]*mat+(1.-np.cos(a))[:,None,None]*(mat@mat)


def bankseat(tree,leg,t,p,yaw,lift,weight,rear):
    _,_,_,begin,stride,origin,turn=leg
    frame=tree.frame(p,yaw)
    point=begin if rear else begin+stride
    shift=point-p
    heading=origin if rear else origin+turn
    n=frame[:,2,:]
    dz=-(shift*n[:,:2]).sum(axis=1)/n[:,2]
    delta=times(frame,np.column_stack([shift,dz-lift]))
    head=np.broadcast_to([math.cos(heading),math.sin(heading)],(len(t),2))
    v=times(frame,np.column_stack([head,-(head*n[:,:2]).sum(axis=1)/n[:,2]]))
    angle=np.arctan2(v[:,1],v[:,0])
    return delta,rotateZ(angle),rotateZ(weight*angle)


def rotateX(angle):
    return np.roll(rotateZ(angle),1,axis=(1,2))


def anchor(tree,leg,t,p,yaw,lift,weight,rear):
    _,_,_,begin,stride,origin,turn=leg
    frame=tree.frame(p,yaw)
    point=begin if rear else begin+stride
    shift=point-p
    heading=origin if rear else origin+turn
    lock=tree.frame(np.broadcast_to(point,p.shape),np.full(len(t),heading))
    dz=tree.at(point)-tree.at(p)
    delta=times(frame,np.column_stack([shift,dz-lift]))
    rel=frame@lock.transpose(0,2,1)
    # Weighted shortest rotation using normalized quaternion lerp on
    # the short contact interval. All seat corrections stay below pi.
    w=np.sqrt(1.+np.trace(rel,axis1=1,axis2=2))*.5
    xyz=np.stack([(rel[:,(i+2)%3,(i+1)%3]-rel[:,(i+1)%3,(i+2)%3])/(4.*w) for i in range(3)],axis=1)
    xyz*=weight[:,None]
    neww=1.-weight+weight*w
    mat=np.zeros_like(rel)
    for i in range(3):
        mat[:,i,(i+1)%3]=-xyz[:,(i+2)%3]
        mat[:,(i+1)%3,i]=xyz[:,(i+2)%3]
    rot=np.eye(3)+2.*(neww[:,None,None]*mat+mat@mat)/((xyz*xyz).sum(axis=1)+neww**2)[:,None,None]
    return delta,rot


class Skin:
    def __init__(self,path,bits=8):
        raw=path.read_bytes()
        doc=json.loads(raw[20:20+int.from_bytes(raw[12:16],'little')])
        nodes=doc['nodes']
        src=weights.extract(path)
        rows=weights.packed(src,bits)
        self.bind={}
        self.above={}
        self.order=weights.NAMES
        self.art=BrushBody.build()
        assert len(self.art.points)==len(src)==1660 and len(self.art.faces)==3228
        for i,name in enumerate(self.order):
            j=doc['skins'][0]['joints'][i]
            v=nodes[j]
            assert v['name']==name and 'rotation' not in v and 'scale' not in v
            self.above.update((nodes[child]['name'],name) for child in v.get('children',[]))
            p=self.above.get(name)
            assert p==self.art.parent[name]
            x,z,y=v['translation']
            xyz=np.array([x,y,z])*100.+(self.bind[p] if p else 0.)
            assert np.max(np.abs(xyz-self.art.bind[name]))<1.e-5
            self.bind[name]=xyz
        self.points=np.array([p for p,w in rows])
        assert np.abs(self.points-[p for p,c,w in self.art.points]).max()<1.e-5
        self.bone={k:complex(x,z) for k,(x,y,z) in self.bind.items()}
        self.joints=np.zeros((2,len(src)),int)
        self.w=np.zeros((2,len(src)))
        for j,(_,ww) in enumerate(rows):
            for i,(k,v) in enumerate(ww):
                self.joints[i,j]=self.order.index(k)
                self.w[i,j]=v/65535.
        assert np.allclose(self.w.sum(axis=0),1.) and (self.w[1]>0.).sum()==160
        self.u=self.points[:,0]+1j*self.points[:,2]
        self.pads={k:slice(*self.art.parts['paw_'+k]) for k in LIMBS}

    def skin(self,angles):
        # The 27 pivots all turn about rest -Y. Compose them as complex
        # rigid transforms in X,Z before blending the original skin.
        A,B={},{}
        for k in self.order:
            p=self.above.get(k)
            r=np.exp(1j*angles.get(k,0.))
            A[k]=A.get(p,1.)*r
            B[k]=B.get(p,0.)+(A.get(p,1.)-A[k])*self.bone[k]
        u,v=[np.stack(np.broadcast_arrays(*[m[k] for k in self.order]),axis=1) for m in (A,B)]
        out=sum(self.w[j]*(u[:,self.joints[j]]*self.u+v[:,self.joints[j]]) for j in range(2))
        return np.stack((out.real,np.broadcast_to(self.points[:,1],out.shape),out.imag),axis=2),A,B

    def pose(self,t,size=1.,distance=0.,initial=0.,feed=0.,alert=0.,rest=0.,beat=0.,look=0.,tail=1.,correct=None,method='bank'):
        t=np.atleast_1d(np.asarray(t,dtype=float))
        travel=ease(0.,1.,t)
        lift=initial*(1.-travel)+(13.-initial)*4.*t*(1.-t) if distance else initial*(1.-travel)
        cycle=2.*math.pi*t
        pulse=.5-.5*np.cos(cycle)
        # Feed, alert and rest are pre-vigilance inputs. The caller
        # supplies the current mouth phase in cycles, including seed.
        listen=alert*(1.-lift/13.)
        idle=1.-np.maximum(listen,lift/13.)
        bite=.5-.5*np.cos(7.*math.pi*beat)
        grazing=feed*idle*(1.-pulse)
        pitch=-.435*grazing+.095*np.sin(cycle)*pulse
        flick=(.04+.076*listen)*np.sin(2.*math.pi*beat)+.048*listen*np.sin(6.*math.pi*beat)
        ear=.79*grazing-.079*listen+.42*rest*idle+1.10*ease(0.,.27,t)*(1.-ease(.71,1.,t))
        if look is None:
            now=beat-(size-.94)/.12
            offset=2.*math.pi*(size-.94)/.12
            look=(np.sin(2.4*now+offset)*.4+np.sin(.71*now+offset)*.6)*(1.-.9*listen)
        angles=dict(spine=pitch,neck=(-.405+.039*bite)*grazing+.097*listen-.14*rest*idle-.22*pulse,
                    head=(-.043+.043*bite)*grazing+.14*pulse,nose=.058*np.sin(7.*math.pi*beat),
                    jaw=-.108*bite*grazing,ear_left=ear+flick,ear_right=ear-.86*flick,
                    tail=-.33*pulse+.04*look)
        at=self.bone
        targets={}
        adjust={}
        resolved={}
        for i,paw in enumerate(LIMBS):
            rear=i>=2
            top,knee,heel=(prefix+paw for prefix in ('base_','bend_','heel_'))
            push=0. if initial else 1.-ease(.045,.092,t)
            touch=ease(.959,.988,t) if i==1 else ease(.954,.985,t)
            h=(-.35*ease(0.,.13,t)*(1.-ease(.26,.56,t)) if rear else
               -.19*ease(.80,.956,t)*(1.-ease(.985,1.,t)))
            shift=-travel*push if rear else (1.-travel)*touch
            x=distance/size*shift-(3.35 if rear else 2.65)*np.sin(cycle)*pulse
            z=.90*pulse-lift*push/size if rear else 2.15*pulse*(1.-touch)-lift*touch/size
            targets[paw]=at[paw]+x+1j*z
            lean=0. if rear else pitch
            start=at['spine']+(at[top]-at['spine'])*np.exp(1j*lean)
            foot=targets[paw]+(at[heel]-at[paw])*np.exp(1j*h)
            # Solve with a circle intersection instead of the live acos path.
            d=foot-start
            l,r=at[knee]-at[top],at[heel]-at[knee]
            if correct is not None and method in ('bank','cache'):
                ground,leg,p,yaw=correct
                w=np.broadcast_to(push if rear else touch,t.shape).copy()
                if rear:
                    w[t<=0.]=0.
                local=self.bind[paw]
                hip=xyz(start,self.bind[top][1])
                raw=np.column_stack([-(3.35 if rear else 2.65)*np.sin(cycle)*pulse,np.zeros_like(t),
                                     (.9 if rear else 2.15)*pulse])+local
                if rear:
                    delta,q,swing=bankseat(ground,leg,t,p,yaw,lift,w,True)
                    if method=='cache':
                        # An available exact previous pose is the comparison.
                        # A miss takes the bank path above with no substitution.
                        dot=ground.frame(p,yaw)[:,2,:]@ground.frame(leg[3][None,:],np.array([leg[5]]))[0,2]
                        use=eligible(0.,1,leg[3],1,leg[3],np.zeros(2),dot,initial)
                        cache=remember(ground,leg,t,p,yaw,lift,w)
                        delta[use],q[use],swing[use]=(a[use] for a in cache)
                    locked=times(q,local)+delta/size
                else:
                    locked=np.column_stack([distance/size*(1.-travel),np.zeros_like(t),-lift/size])+local
                goal=raw+(locked-raw)*w[:,None]
                heel_offset=xyz((at[heel]-at[paw])*np.exp(1j*h),self.bind[heel][1]-local[1])
                heel_goal=goal+heel_offset
                reach=heel_goal-hip
                dy=self.bind[heel][1]-self.bind[top][1]
                d=reach[:,0]+1j*reach[:,2]
                if rear:
                    check=reach[:,2]**2+reach[:,1]**2-dy*dy
                    assert np.min(check)>0.
                    fixed=-np.sqrt(check)
                    roll=np.arctan2(reach[:,1],-reach[:,2])-np.arctan2(dy,-fixed)
                    d=reach[:,0]+1j*fixed
                    aim=rotateX(roll)
                    assert np.max(np.linalg.norm(times(aim,xyz(d,dy))-reach,axis=1))<1.e-6
                    adjust[top]=adjust[knee]=(aim,hip,hip)
                    adjust[heel]=(np.tile(np.eye(3),(len(t),1,1)),hip+xyz(d,dy),heel_goal)
                    adjust[paw]=(swing,hip+xyz(d,dy)-heel_offset,goal)
                span=abs(d)
                assert (span<abs(l)+abs(r)).all() and (span>abs(abs(l)-abs(r))).all()
                targets[paw]=goal[:,0]+1j*goal[:,2]
                resolved[paw]=goal
            elif correct is not None:
                ground,leg,p,yaw=correct
                w=np.broadcast_to(push if rear else touch,t.shape)
                delta,q=anchor(ground,leg,t,p,yaw,lift,w,rear)
                local=self.bind[paw]
                raw=np.column_stack([x-distance/size*shift,np.zeros_like(t),
                                 z+lift*w/size])+local
                goal=raw+(times(q,local)-local)+w[:,None]*(delta/size+local-raw)
                hip=xyz(start,self.bind[top][1])
                heel_offset=xyz((at[heel]-at[paw])*np.exp(1j*h),self.bind[heel][1]-local[1])
                heel_goal=goal+times(q,heel_offset)
                reach=heel_goal-hip
                dy=self.bind[heel][1]-self.bind[top][1]
                span=np.sqrt(np.maximum((reach*reach).sum(axis=1)-dy*dy,0.))
                d=reach[:,0]+1j*reach[:,2]
                d*=span/np.abs(d)
                assert (span<abs(l)+abs(r)).all() and (span>abs(abs(l)-abs(r))).all(),(leg[0],paw,(abs(l)+abs(r)-span).min(),(span-abs(abs(l)-abs(r))).min())
                aim=align(xyz(d,dy),reach)
                adjust[top]=adjust[knee]=(aim,hip,hip)
                adjust[heel]=adjust[paw]=(q,hip+xyz(d,dy),heel_goal)
                resolved[paw]=goal
            front=(abs(d)**2+abs(l)**2-abs(r)**2)/(2.*abs(d))
            high=np.sqrt(np.maximum(abs(l)**2-front**2,0.))
            v=(front-1j*np.sign(np.angle(r)-np.angle(l))*high)*d/abs(d)
            first,second=np.angle(v/l),np.angle((d-v)/r)
            angles[top]=first-lean
            angles[knee]=second-first
            angles[heel]=h-second
            angles[paw]=-h
        cloud,a,b=self.skin(angles)
        if correct is not None:
            result=np.zeros_like(cloud)
            for i,k in enumerate(self.order):
                j,slot=np.where((self.joints==i)&(self.w>0.))
                z=a[k]*at[k]+b[k]
                x0=xyz(np.broadcast_to(z,t.shape),self.bind[k][1])
                turn=np.broadcast_to(a[k],t.shape)[:,None]
                pt=turn*(self.u[slot]-at[k])
                positions=np.stack([pt.real,np.broadcast_to(self.points[slot,1]-self.bind[k][1],pt.shape),pt.imag],axis=2)
                positions+=x0[:,None,:]
                if k in adjust:
                    M,O,P=adjust[k]
                    positions=(positions-O[:,None,:])@M.transpose(0,2,1)+P[:,None,:]
                    if k in LIMBS:
                        assert np.linalg.norm(times(M,x0-O)+P-resolved[k],axis=1).max()<1.e-6
                elif k in LIMBS:
                    assert np.linalg.norm(x0-resolved[k],axis=1).max()<1.e-6
                result[:,slot,:]+=positions*self.w[j,slot][None,:,None]
            return result*(size*tail),lift
        error=max(abs(a[k]*at[k]+b[k]-targets[k]).max() for k in LIMBS)
        assert error<1.e-6,error
        return cloud*(size*tail),lift
class Floor:
    def __init__(self,path):
        data=path.read_bytes()
        assert hashlib.sha256(data).hexdigest()=='eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752'
        self.h=np.frombuffer(data,dtype='<i4').reshape(257,257)
    def at(self,p):
        uv=p[...,:2]/400.+128.
        xy=np.floor(uv).astype(int)
        x,y=xy[...,0],xy[...,1]
        dx,dy=uv[...,0]-x,uv[...,1]-y
        assert xy.min()>=0 and xy.max()<256
        a,b,c,d=self.h[y,x],self.h[y,x+1],self.h[y+1,x],self.h[y+1,x+1]
        return np.where(dx+dy<=1.,a+dx*(b-a)+dy*(c-a),d+(1.-dx)*(c-d)+(1.-dy)*(b-d))

    def frame(self,p,yaw):
        z=self.at(p)
        front=np.stack([np.cos(yaw),np.sin(yaw)],axis=1)
        across=np.stack([-front[:,1],front[:,0]],axis=1)
        a=np.column_stack([front,(self.at(p+front*17.)-z)/17.])
        b=np.column_stack([across,(self.at(p+across*12.)-z)/12.])
        normal=np.cross(a,b)
        normal/=np.linalg.norm(normal,axis=1)[:,None]
        a/=np.linalg.norm(a,axis=1)[:,None]
        return np.stack([a,np.cross(normal,a),normal],axis=1)

    def apply(self,cloud,p,yaw,lift):
        orient=self.frame(p,yaw)
        root=np.column_stack([p,self.at(p)+.12+lift])
        pts=cloud@orient+root[:,None,:]
        return pts,pts[:,:,2]-self.at(pts)


def bounds(path,key=2875984910):
    text=path.read_text(errors='replace')
    section=text.split('VALLEY_GENESIS recipe=8 digest=845b1ddb')[1]
    member=mix(key^mix(1))
    size=.94+.12*seed(member)
    rows=re.findall(r'WILDS_BOUND key='+str(key)+r' serial=(\d+) clock=(\S+) escape=(\d) .*?ax=(\S+) ay=(\S+) bx=(\S+) by=(\S+)',section)
    states=re.findall(r'WILDS_PATH kind=5 id='+str(member)+r' time=(\S+) xyz=(\S+) valid=1 effort=(\S+)',section)
    path=np.array([[float(t),*map(float,p.split(',')),float(arc)] for t,p,arc in states])
    return member,size,np.asarray(rows,dtype=float),path


def steps(rows,yaw=math.atan2(-.908,.418)):
    for serial,start,alarm,ax,ay,bx,by in rows:
        begin=np.array([ax,ay])
        stride=np.array([bx-ax,by-ay])
        end=math.atan2(stride[1],stride[0])
        yield int(serial),start,alarm,begin,stride,yaw,math.remainder(end-yaw,2.*math.pi)
        yaw=end


def plane(t,leg):
    serial,start,alarm,begin,stride,yaw,turn=leg
    age=t*(.24 if alarm else .46)
    p=begin+stride*ease(0.,1.,t)[:,None]
    return p,yaw+turn*ease(0.,.15,age),start+age

def residents(path):
    text=path.read_text(errors='replace')
    section=text.split('VALLEY_GENESIS recipe=8 digest=845b1ddb')[1]
    sites=[(np.array([float(x),float(y)]),math.atan2(float(v),float(u))) for x,y,u,v in
           re.findall(r'WILDS_SITE kind=5 p=X=(\S+) Y=(\S+) Z=\S+ forward=X=(\S+) Y=(\S+)',section)]
    assert sites
    groups={}
    for key,serial,clock,escape,x,y,ax,ay,bx,by in re.findall(
            r'WILDS_BOUND key=(\d+) serial=(\d+) clock=(\S+) escape=(\d) x=(\S+) y=(\S+) ax=(\S+) ay=(\S+) bx=(\S+) by=(\S+)',section):
        key=int(key)
        yaw,=[a for p,a in sites if math.dist(p,(float(x),float(y)))<.009]
        groups.setdefault(key,(yaw,[]))[1].append(list(map(float,(serial,clock,escape,ax,ay,bx,by))))
    for key,(yaw,rows) in groups.items():
        legs=list(steps(np.array(rows),yaw))
        for left,right in zip(legs,legs[1:]):
            assert np.linalg.norm(left[3]+left[4]-right[3])<.015 and left[1]<right[1]
        yield key,mix(key^mix(1)),legs


def scan(rig,floor,log,frames=37,method="bank"):
    output=[]
    for key,member,legs in residents(log):
        size=.94+.12*seed(member)
        for leg in legs:
            t=np.unique(np.r_[np.linspace(0.,1.,frames),.015,.030,.045,.046,.0475,.052,.0575,.0675,
                              .08,.948,.954,.959,.974,.985,.988,.994])
            p,yaw,clock=plane(t,leg)
            c,l=rig.pose(t,size,np.linalg.norm(leg[4]),alert=leg[2],feed=1.-leg[2],
                         beat=clock+seed(member),look=None,method=method,
                         correct=None if method=='old' else (floor,leg,p,yaw))
            pts,d=floor.apply(c,p,yaw,l)
            i,j=np.unravel_index(d.argmin(),d.shape)
            low=[d[:,v].min(axis=1) for v in rig.pads.values()]
            slips=[]
            for a,(k,v) in enumerate(rig.pads.items()):
                rear=k.startswith('rear')
                ref=0 if rear else -1
                m=t<=.045 if rear else t>=(.985 if a==0 else .988)
                pad=pts[:,v,:]
                marker=d[ref,v].argmin()
                slips.append(np.linalg.norm(pad[m,marker]-pad[ref,marker],axis=1).max())
            def part(k):
                return d[:,slice(*rig.art.parts[k])].min()
            output.append((key,leg[0],math.degrees(leg[-1]),d.min(),t[i],j,
                           min(g[-1] for g in low),max(g[-1] for g in low),*slips,part("tail"),part("coat"),part("jaw"),
                           min(part("haunch_"+k) for k in LIMBS)))
    return np.array(output)


def summary(method,a):
    low=a[a[:,3].argmin()]
    print(method,'legs',len(a),'worst key,serial,phase,vertex',
          int(low[0]),int(low[1]),round(low[4],6),int(low[5]))
    print('min skin, settled range, loaded toe travel FL FR HL HR, tail coat jaw haunch in mm',
          np.round(10.*np.r_[low[3],a[:,6].min(),a[:,7].max(),a[:,8:12].max(axis=0),
                             a[:,12:].min(axis=0)],4))
    print('below bed',[(int(k),int(s),round(float(z)*10.,4)) for k,s,_,z,*rest in a if z<0.][:12])


def freshness():
    baseline=[.01,271,np.zeros(3),271,np.zeros(3),np.zeros(2),.99,0.]
    assert eligible(*baseline)
    for i,v in ((0,.201),(0,-.001),(3,272),(4,np.array([.031,0.,0.])),
                (4,np.array([0.,0.,-.031])),(5,np.array([.002,0.])),(6,.98),(7,.001)):
        test=baseline.copy()
        test[i]=v
        assert not eligible(*test)


def feeding(rig):
    beat=np.linspace(0.,2.,57)
    cloud,_=rig.pose(beat*0.,feed=1.,beat=beat)
    a,b=rig.art.parts['jaw']
    floor=cloud[:,:,2]+.12
    jaw=floor[:,a:b].min(axis=1)
    assert floor.min()>.14 and 2.3<jaw.min()<2.4 and 2.4<jaw.max()<2.5
    print('level feeding in mm, minimum sole, jaw low/high',
          np.round(np.array([floor.min(),jaw.min(),jaw.max()])*10.,4))


def comparison(glb,grid,log,options):
    assert __debug__
    floor=Floor(grid)
    rig=Skin(glb,16 if '--16' in options else 8)
    freshness()
    feeding(rig)
    member,size,rows,route=bounds(log)
    assert member==2670579147 and len(rows)>0
    if len(route):
        error=route[:,3]-floor.at(route[:,1:3])-11.82*size-.12-route[:,4]*13.
        assert np.max(abs(error))<.03
        print('actual path samples and max centre error (mm)',len(route),np.max(abs(error))*10.)
    methods=['bank','cache']
    if '--before' in options:
        methods.insert(0,'old')
    if '--both' in options:
        methods.append('lock')
    values={}
    for method in methods:
        a=scan(rig,floor,log,21 if '--short' in options else 37,method)
        assert len(a) and np.isfinite(a).all()
        summary(method,a)
        values[method]=a
    bank,cache=values['bank'],values['cache']
    assert np.array_equal(bank[:,:3],cache[:,:3])
    assert np.max(abs(bank[:,6:10]-cache[:,6:10]))<1.e-6
    assert np.min(cache[:,12:])>0.
    if '--red' in options:
        assert len(cache)==63 and len(set(cache[:,0]))==18 and len(route)==991
        low=bank[bank[:,3].argmin()]
        assert tuple(low[[0,1,5]])==(255259794,3,1633) and abs(low[4]-.045)<1.e-8
        assert -.042<low[3]<-.041 and .026<cache[:,3].min()<.028
        assert cache[:,10:12].max()<.0001 and .22<cache[:,8:10].max()<.221
    if np.min(cache[:,3])<0.:
        raise ValueError('additional below-floor witness')


if __name__=='__main__':
    assert set(sys.argv[4:])<={'--before','--both','--16','--short','--red'}
    comparison(*(Path(p) for p in sys.argv[1:4]),sys.argv[4:])
