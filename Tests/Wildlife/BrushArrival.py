"""Approach to the signed 454. Uses the existing exported BrushWalk-147,
the actual outside ground and recorded host positions. No asset writes.
"""
from pathlib import Path
import math
import struct
import BrushWalk as w
import TestBrushWalk as check
import BrushWalkImport as trial
import RefugeGrade as grade
from RefugeGrade import np
import Trace454 as tr

require=w.require
mesh=w.brush['build']()
# Rounded field controls only. The renderer uses the current real legs.
A=np.array([-30156.214,23983.698]);B=np.array([-30014.781,23898.718]);C=np.array([-29964.108,23868.272])
P=np.array([-30095.63,23923.22])
prior=math.atan2(*(A-P)[::-1])-math.atan2(-tr.OUT[1],-tr.OUT[0])
prior=math.remainder(prior-w.ANGLE,2.*math.pi)+w.ANGLE


def floor(x,y):
    return 816.+np.minimum(.1075*(x+30000.),-.02*(x+30000.))+.095*(y-23600.)


def basis(k,t):
    slope=.1075-.1275*w.run['ramp'](.19,.82,t) if k else .1075
    nx=np.array([-slope,-.095,1.])
    nx/=np.linalg.norm(nx)
    x,y=-tr.OUT[0],-tr.OUT[1]
    f=np.array([x,y,x*slope+y*.095])
    f/=np.linalg.norm(f)
    return check.yaw(w.ANGLE if k else prior+(w.ANGLE-prior)*w.run['ramp'](0.,.15,t*.26))@np.array([f,np.cross(nx,f),nx])


def here(k,t):
    a,b=(B,C) if k else (A,B)
    x,y=a+(b-a)*w.smooth(t)
    return np.array([x,y,floor(x,y)+.12+52.*t*(1.-t)])


def decode(offers,terrain,glb):
    fixed=grade.support(offers,terrain)[0]
    height=struct.unpack('<66049i',terrain.read_bytes())
    require(tuple(height[j*257+i] for i,j in ((52,188),(53,188),(53,187),(54,187)))==
            (811,854,816,808),'unverified approach support')
    require(np.max(np.abs(basis(1,1.)-check.yaw(w.ANGLE)@fixed))<1.e-10,'wrong threshold')
    require(glb.stat().st_size==trial.PIN[0],'wrong body length')
    raw=glb.read_bytes()
    src=trial.review['checked'](trial.LABEL,raw)
    body=grade.Body(src)
    clips={name:(tracks,mat) for name,tracks,mat in trial.apron['angles']['decode'](raw)
           if name in ('Bound','EnterFold')}
    def pose(t):
        return trial.apron['prior']['evaluate'](*clips['Bound'],src[-1],t)
    next_pose=trial.apron['prior']['evaluate'](*clips['EnterFold'],src[-1],0.)
    end,_=adjust(1,1.,pose(1.))
    require(trial.review['compare'](end,next_pose,src[-1],.025)<.025,'jump at fold')
    require(trial.review['compare'](adjust(0,1.,pose(1.))[0],adjust(1,0.,pose(0.))[0],
                                     src[-1],.025)<.025,'jump at landing')
    return body,pose


def cue(frame,amount):
    # Bound 0 has a neutral chest. Change only the head chain during
    # the listener's stationary interval. UE component axes are rows.
    out=dict(frame)
    for name,delta,children in (
            ('neck',-.10,('neck','head','ear_left','ear_right','nose','jaw')),
            ('ear_left',-.15,('ear_left',)),('ear_right',.105,('ear_right',))):
        a=delta*amount
        c,s=math.cos(a),math.sin(a)
        rotate=np.array([[c,0.,-s],[0.,1.,0.],[s,0.,c]])
        anchor,axes=out[name]
        for joint in children:
            point,basis0=out[joint]
            out[joint]=np.asarray(anchor)+(np.asarray(point)-anchor)@rotate,basis0@rotate
    return out


def lock(paw,t):
    rear=paw.startswith('rear')
    right=paw.endswith('right')
    release=(.043,.078) if rear else (.007,.019)
    load=(.962,.995) if rear else ((.982,.992) if right else (.978,.989))
    if t<=.5:
        return 0.,1.-w.run['ramp'](*release,t)
    return 1.,w.run['ramp'](*load,t)


def unit(p):
    n=np.linalg.norm(p)
    if not n>1.e-6:raise ValueError('degenerate limb')
    return p/n


def skew(v):
    x,y,z=v
    return np.array([[0.,-z,y],[z,0.,-x],[-y,x,0.]])


def align(a,b):
    a,b=unit(a),unit(b)
    s=skew(np.cross(a,b))
    if a@b<-.99:raise ValueError('antipodal')
    return (np.eye(3)+s+(s@s)/(1.+a@b)).T


def blend(r,s,w):
    if w in (0.,1.):return s if w else r
    q=(r.T@s).T
    a=math.acos(max(-1.,min(1.,(np.trace(q)-1.)*.5)))
    if a<1.e-9:return r
    k=(q-q.T)/(-2.*math.sin(a))
    return r@(np.eye(3)+k*math.sin(w*a)+(k@k)*(1.-math.cos(w*a)))


def adjust(k,t,frame):
    out=dict(frame)
    placed=basis(k,t)
    slack=100.
    for paw in w.run['FEET']:
        end,weight=lock(paw,t)
        if weight==0.:continue
        a,b,c=[stem+paw for stem in ('base_','bend_','heel_')]
        anchors=basis(k,end)
        target=((here(k,end)-here(k,t))/grade.SIZE+mesh.bind[c]@anchors)@placed.T
        A0,M,H,T=[np.array(frame[j][0]) for j in (a,b,c,paw)]
        u,v,h,tips=[np.array(frame[j][1]) for j in (a,b,c,paw)]
        goal=H+(target-H)*weight
        top,dist,bottom=map(np.linalg.norm,(M-A0,goal-A0,H-M))
        free=min(top+bottom-dist,dist-abs(top-bottom))
        slack=min(slack,free)
        if free<.001:raise ValueError((k,t,paw,free))
        axis=unit(goal-A0)
        pole=unit(M-A0-axis*(axis@(M-A0)))
        along=(top*top+dist*dist-bottom*bottom)/(2.*dist)
        joint=A0+axis*along+pole*math.sqrt(top*top-along*along)
        out[a]=A0,u@align(M-A0,joint-A0)
        out[b]=joint,v@align(H-M,goal-joint)
        heel=blend(h,anchors@placed.T,weight)
        out[c]=goal,heel
        out[paw]=goal+(T-H)@h.T@heel,blend(tips,anchors@placed.T,weight)
    return out,slack


def envelope(cloud,origin):
    # Either reference plane bounds the ground from above across the
    # ridge. Use one for the entire mesh, even for straddling triangles.
    x,y,z=cloud.T
    east=.1075 if origin[0]<-30000. else -.020
    gap=z-(816.+east*(x+30000.)+.095*(y-23600.))
    ground=gap.min()/math.hypot(1.,east,.095)
    edge=(200.-abs(x+y+6200.)).min()/math.sqrt(2.)
    lip=np.array([*tr.LIP,tr.plane(*tr.LIP)])
    nose=np.array([-tr.OUT[0],-tr.OUT[1],.02*tr.OUT[0]-.095*tr.OUT[1]])
    other=min(edge,(24000.-y).min(),(y-23600.).min(),-30.-((cloud-lip)@unit(nose)).max())
    return ground,other


def sample(k,t,body,pose):
    frame=pose(t)
    fitted,slack=adjust(k,t,frame)
    axis,origin=basis(k,t),here(k,t)
    errors=[]
    for data in (frame,fitted):
        cloud=body.vertices(data)@axis+origin
        drag=0.
        for paw in w.run['FEET']:
            when,amount=lock(paw,t)
            if amount<1.:continue
            pad,axes=data[paw]
            for tip in (0.,1.6):
                expected=(np.array(mesh.bind[paw])+[tip,0.,0.])*grade.SIZE@basis(k,when)+here(k,when)
                actual=(np.asarray(pad)+tip*np.asarray(axes[0]))*grade.SIZE@axis+origin
                drag=max(drag,math.dist(actual,expected))
        errors.extend((*envelope(cloud,origin),-drag))
    return [slack,*errors]


def reconstruct(body,pose):
    # Independent forward evaluation. Only local rotations can be written
    # by the native adapter, so discard the solved translations completely.
    # Compose bind translations and float32 local matrices down the tree.
    worst=0.
    before=after=0.
    for k in (0,1):
        for t in [j/421. for j in range(422) if j<42 or j>391]:
            original=pose(t)
            fitted,_=adjust(k,t,original)
            final={}
            for name in body.names:
                parent=mesh.parent[name]
                p=np.array(mesh.bind[name])
                rotation=np.array(fitted[name][1])
                if parent is not None:
                    world,axes=final[parent]
                    local=rotation@np.array(fitted[parent][1]).T
                    rotation=local.astype('f')@axes
                    p=world+(p-mesh.bind[parent]).astype('f')@axes
                final[name]=p,rotation
            diff=body.vertices(final)-body.vertices(fitted)
            worst=max(worst,np.linalg.norm(diff,axis=1).max())
            for paw in w.run['FEET']:
                when,weight=lock(paw,t)
                if weight<1.:continue
                root=here(k,t)
                rest=here(k,when)
                for tip in (0.,1.6):
                    expected=(np.array(mesh.bind[paw])+[tip,0.,0.])*grade.SIZE@basis(k,when)+rest
                    for i,data in enumerate((original,final)):
                        xyz,axes=data[paw]
                        pad=(np.array(xyz)+tip*np.array(axes[0]))*grade.SIZE@basis(k,t)+root
                        gap=math.dist(expected,pad)
                        if i:after=max(after,gap)
                        else:before=max(before,gap)
    require(worst<.001 and before>1. and after<.001,'rotations cannot reproduce placement')
    print('held-out float32 forward chain mm, vertex error, slip before / after',
          *(round(x*10.,7) for x in (worst,before,after)))


def sweep(body,pose):
    # Verify the actual C++ intervals before evaluating subframe reach.
    import re
    source=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/Wildlife/WildBrushArrival.h'
    code=source.read_text().split('static double Weight(')[1].split('}')[0]
    pairs=re.findall(r'Coast::Ramp\(([.0-9]+),([.0-9]+),U\)',code)
    require(len(pairs)==5,'unexpected native contact count')
    for paw in ('front_left','front_right','rear_left','rear_right'):
        rear=paw.startswith('rear')
        for j in range(1001):
            t=j/1000.
            i=int(rear) if j<=500 else 2 if rear else 3+int(paw.endswith('right'))
            a,b=map(float,pairs[i])
            weight=w.run['ramp'](a,b,t)
            require(lock(paw,t)[1]==(1.-weight if j<=500 else weight),'native contact timing')
    reconstruct(body,pose)
    for k in (0,1):
        # Independent of authored keys, plus both sides of each contact.
        times={i/480. for i in range(481)} | {i/197. for i in range(198)}
        for end in (.007,.019,.043,.078,.962,.978,.982,.989,.992,.995):
            times.update((end-.0001,end,end+.0001))
        vals=np.array([sample(k,t,body,pose) for t in sorted(times)])
        slack,old,_,slip,ground,edge,move=vals.min(axis=0)*10.
        print('hop',k+1,'samples',len(vals),'joint, floor, edge, original and fitted stance drift mm',
              *(round(v,6) for v in (slack,ground,edge,-slip,-move)))
        require(slack>1. and ground>.9 and edge>10. and -slip>4. and -move<.01,'invalid approach')
    for t in np.linspace(0.,1.,37):
        origin=here(0,0.)
        bone,_=adjust(0,0.,pose(0.))
        cloud=body.vertices(cue(bone,t))@basis(0,0.)+origin
        low,edge=envelope(cloud,origin)
        require(low>.09 and edge>1.,'listener left the accepted floor')
    # A translated skin or sampling the entire approach on the final
    # plane is not an equivalent presentation.
    cloud=body.vertices(pose(0.))@basis(0,0.)+here(0,0.)
    require(envelope(cloud-[0.,0.,.25],here(0,0.))[0]<0. and
            envelope(cloud+[0.,4.,0.],here(0,0.))[1]<0.,'edge controls')
    require((cloud[:,2]-816.+.02*(cloud[:,0]+30000.)-.095*(cloud[:,1]-23600.)).min() < -10.,
            'single face looked valid')
