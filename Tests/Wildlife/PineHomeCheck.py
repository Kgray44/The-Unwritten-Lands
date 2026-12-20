"""Compare the measured portal with the actual Arbor Spire bole and skin."""
import math
from pathlib import Path
import sys
import PineLandingCheck as check
import PineWindfall as walk
import PineHome as home
import Spruce

np,land=check.np,check.land
spring=home.spring
require,PAWS=home.require,home.PAWS
RAD=16.*home.SCALE
Z=np.array([0.,0.,1.])


def shaft(tier):
    # Both Arbor Spruce and Needle use this exact lower geometry.
    trunk=Spruce.Mesh()
    Spruce.bole(trunk,Spruce.HABITS['Spire'],tier)
    require(len(trunk.faces)==(3166,1250,480,48)[tier],'changed bark')
    tri=np.array(trunk.points,dtype=np.float32).astype(float)[np.array(trunk.faces)]
    c,s=math.cos(home.PORTAL),math.sin(home.PORTAL)
    b=(tri-(4.,-2.,56.))@np.array([[0.,s,c],[0.,-c,s],[1.,0.,0.]])*home.SCALE
    return b,b.min(axis=1),b.max(axis=1)


def setup():
    m=home.esc['art']['build']()
    bind=home.esc['binding'](m)
    return m,bind


def local(pts):
    return pts[:,[0,2,1]]+(0.,0.,RAD)


def end(raw,names):
    skin=check.Skin(raw)
    poses=check.samples(raw,names)
    return local(skin.vertices(next(mat for r,t,mat in poses if r==names[-1] and t==1.)))


def gaps(pts,m,tree):
    return [float(check.gaps(pts[check.foot_vertices(m,p)],tree).min()) for p in PAWS]


class Trail:
    """Repeat Excursion::At and FQuat::Slerp in island metres converted to cm."""
    def __init__(self,source):
        tree,base,cm,claims,solids,xy=source
        stop,start,low,margin,error=walk.approach(source,3.225,-1)
        require(abs(low-home.PORTAL)<1.e-9 and abs(float(tree['Scale'])-home.SCALE)<1.e-9 and
                margin>.36 and error<1.e-5,'wrong return portal')
        self.cm=cm
        self.scale=float(tree['Scale'])
        self.bed=np.array(xy.axes[2])
        self.log=np.array(xy.axes).T
        self.stop=np.array((*stop,walk.at(cm,stop)[0]))*100.+Z*(6.4/self.bed[2])
        self.start=np.array((*start,walk.at(cm,start)[0]))*100.+Z*(6.4/self.bed[2])
        self.distance=math.dist(start,stop)*100.
        self.f=(self.stop-self.start)/np.linalg.norm(self.stop-self.start)
        self.side=np.cross(self.bed,self.f)
        self.yaw=math.radians(float(tree['Yaw']))
        self.out=np.array([math.cos(self.yaw+low),math.sin(self.yaw+low),0.])
        self.across=np.cross(self.out,Z)
        c,s=math.cos(self.yaw),math.sin(self.yaw)
        self.core=np.array((*base,float(tree['Z'])))*100.+home.SCALE*np.array((4.*c+2.*s,4.*s-2.*c,56.))
        self.high=self.core+(RAD+6.4)*self.out
        self.basis=np.array([Z,self.across,self.out])
        _,front,side,bed=spring.frame('ForestReady',1.)
        require(math.dist(self.f,self.log@front)<1.4 and math.dist(self.log@bed,self.bed)<1.e-10,
                'landing frame')
        self.front=self.log@front
        self.left=self.log@side
        require(math.dist(self.pivot(1.)[1],self.f)<1.e-8,'turn target')
        self.bounds=[]
        remain=self.distance
        while remain>1.e-7:
            n=remain if remain<=59.*1.23 else min(59.,remain*.71)
            self.bounds.append(n)
            remain-=n
        require(len(self.bounds)==4,'ordinary escape stride count')
        # Float64 shortest-arc rotation of the rigid frame, column vectors.
        A=np.column_stack((self.f,self.side,self.bed))
        B=self.basis.T
        delta=B@A.T
        self.theta=math.acos((delta.trace()-1.)*.5)
        self.skew=(delta-delta.T)*(.5/math.sin(self.theta))
        self.A=A

    def pivot(self,t):
        yaw=home.angle(t)
        f=self.front*math.cos(yaw)+self.left*math.sin(yaw)
        return self.start,f,np.cross(self.bed,f),self.bed

    def bound(self,t,index):
        u=t*t*(3.-2.*t)
        along=(sum(self.bounds[:index])+self.bounds[index]*u)/self.distance
        centre=self.start+(self.stop-self.start)*along+Z*(32.*t*(1.-t))
        return centre,self.f,self.side,self.bed

    def rise(self,t):
        u=t*t*(3.-2.*t)
        centre=self.stop+(self.high-self.stop)*u+Z*(56.*t*(1.-t))
        w=self.skew
        angle=self.theta*u
        basis=(np.eye(3)+w*math.sin(angle)+w@w*(1.-math.cos(angle)))@self.A
        return centre,*basis.T

    def local(self,points):
        return (points-self.core)@self.basis.T


def ground(points,cm):
    u,v=((points[:,:2]+51200.)/400.).T
    s,t=u%1,v%1
    k=v.astype(int)*257+u.astype(int)
    a,b,c=cm[k+258*(s+t>1)],cm[k+1],cm[k+257]
    return points[:,2]-abs(1.-s-t)*a-np.minimum(s,1.-t)*b-np.minimum(t,1.-s)*c


def pivot(raw,model,bind,trail,prior,iterator):
    skin=check.Skin(raw)
    fixed={}
    floor=1.e6
    joins=[]
    locked=naive=0.
    counts=[0,0,0,0]
    height=0.
    cm=np.array(trail.cm)
    first=last=turn=end=None
    for role,t,mat in iterator:
        v=skin.vertices(mat)
        if role=='BankTurn':
            frame=trail.pivot(t)
            p=check.place(v,frame)
            floor=min(floor,ground(p,cm).min())
            if t==0.: first=p
            if t==1.: turn=p
            count=0
            for i,paw in enumerate(PAWS):
                yaw,lift=home.swing(i,t)
                if lift>1.e-8:continue
                counts[i]+=1
                count+=1
                socket=check.place(100.*np.array(mat[paw])[:,3],frame)
                # Independently recover the pad from a fixed angle on the
                # terrain plane, including dorsal compensation for the turn.
                x,_,y=bind[paw]
                local=(x*math.cos(yaw)-y*math.sin(yaw),x*math.sin(yaw)+y*math.cos(yaw))
                want=trail.start-6.4*trail.bed+local[0]*trail.front+local[1]*trail.left
                locked=max(locked,np.linalg.norm(socket-want))
                ids=check.foot_vertices(model,paw)
                planted=p[ids]
                heel=fixed.setdefault((i,yaw),planted)
                locked=max(locked,np.linalg.norm(heel-planted,axis=1).max())
                height=max(height,ground(planted,cm).min())
                # Control uses the same feet with only actor rotation.
                naive=max(naive,np.linalg.norm(check.place(np.array(bind[paw]),frame)-want))
            require(count>=2,'unsupported shuffling step')
        elif role=='Bound':
            for index in range(4):
                p=check.place(v,trail.bound(t,index))
                floor=min(floor,ground(p,cm).min())
                if t==0.:
                    joins.append(p)
                if t==1.:
                    if index<3:joins.append(p)
                    else:end=p
        else:
            if t==0.:last=check.place(v,trail.rise(t))
            break
    if first is not None:
        pairs=[(prior,first),(turn,joins[0]),(end,last)]+list(zip(joins[4:],joins[1:4]))
        seam=max(np.linalg.norm(a-b,axis=1).max() for a,b in pairs)
        require(seam<.001,'broken join')
    else:seam=0.
    print('ground count',counts,'max pad drift and rigid control cm',locked,naive,'contact height',height,
          'minimum floor',floor,'largest seam',seam)
    require(locked<.02 and min(counts)>=45 and naive>1. and floor>.01 and height<.05,'plant or drift')
    return floor,locked,height


def cylinder(pts,faces):
    # Every triangle must lie beyond a tangent plane to the infinite
    # carrier. A vertex-only distance test could miss a crossing chord.
    tri=pts[:,1:][faces]
    v=tri.mean(axis=1)
    v/=np.linalg.norm(v,axis=1)[:,None]
    return np.min(np.einsum('ijk,ik->ij',tri,v))-RAD


def cuts(raw):
    # Distinct from author keys and midpoint checks. Decode the actual
    # quaternions and check at irrationally spaced intermediate phases.
    rig=land.rig
    size=int.from_bytes(raw[12:16],'little')
    doc=land.stage['json'].loads(raw[20:20+size])
    data=memoryview(raw)[28+size:]
    parents={j:i for i,node in enumerate(doc['nodes']) for j in node.get('children',[])}
    for index,clip in enumerate(doc['animations']):
        tracks={}
        for ch in clip['channels']:
            out=clip['samplers'][ch['sampler']]['output']
            tracks[ch['target']['node'],'rotation']=rig['vectors'](doc,data,out)
        for k in range(96):
            f=((k+.5+index*96)*math.sqrt(3.))%1.
            values={}
            for key,keys in tracks.items():
                a,b=keys[k:k+2]
                angle=math.acos(min(1.,land.dot(a,b)))
                require(angle<.5,'quaternion discontinuity')
                mix=f if angle<1.e-5 else math.sin(f*angle)/(math.sin(f*angle)+math.sin((1.-f)*angle))
                values[key]=land.unit(land.add(a,land.mul(land.sub(b,a),mix)))
            yield clip['name'],(k+f)/96.,rig['mats'](doc['nodes'],parents,values)


def grip(raw,tier,model,trail,original):
    b=shaft(tier)
    skin=check.Skin(raw)
    floor=slide=1.e6
    cm=np.array(trail.cm)
    base=check.intersections(original[skin.faces],b)
    require(base and min(gaps(original,model,b))<-.1,'missing stock Catch negative')
    tail=np.arange(*model.parts['brush'])
    tail_gap=1.e6
    count=0
    terminal=None
    for iterator in (check.samples(raw,home.ROLES),cuts(raw)):
        for role,t,mat in iterator:
            if role!='SpireCatch':continue
            count+=1
            pts=check.place(skin.vertices(mat),trail.rise(t))
            p=trail.local(pts)
            if t==1.:terminal=gaps(p,model,b)
            floor=min(floor,ground(pts,cm).min())
            # A single support plane suffices at distance. Otherwise
            # qualify all 4,128 triangles using individual tangent planes.
            radius=p[:,2].min()-RAD
            if radius<.7:radius=cylinder(p,skin.faces)
            slide=min(slide,radius)
            tail_gap=min(tail_gap,p[tail,2].min()-RAD)
            require(not check.intersections(p[skin.faces],b),'intersected real Spire wood')
    print('tier',tier,'skin samples',count,'prior pairs',len(base),'min floor / cylinder / tail cm',
          floor,slide,tail_gap,'terminal cm',terminal)
    require(count==289 and floor>.01 and slide>.03 and tail_gap>1. and
            min(terminal)>.035 and max(terminal)<(.41 if tier==2 else .09),'grip clearance')


def run(folder,log):
    import hashlib
    import PineCrossing
    source=walk.read(folder,log)
    trail=Trail(source)
    m,bind=setup()
    previous=PineCrossing.encode()
    require(hashlib.sha256(previous).hexdigest()==PineCrossing.PIN[1] and
            hashlib.sha256(spring.study(m)).hexdigest()=='47d367c2c2f8df93eddd30852691ebfb2152b98b99355b4a3bd1634807ab07a2',
            'wrong departure brake or preceding actions')
    mat=next(mat for r,t,mat in check.samples(previous,PineCrossing.ROLES) if (r,t)==('ForestReady',1.))
    original=home.esc['study'](m)
    old=check.Skin(original)
    last=next(mat for r,t,mat in check.samples(original,home.esc['CLIPS']) if (r,t)==('Catch',1.))
    reference=local(old.vertices(last))
    pos=check.place(check.Skin(previous).vertices(mat),spring.frame('ForestReady',1.))
    prior=(pos-spring.FINISH)@trail.log.T+trail.start
    print('portal',home.PORTAL,'turn degrees',math.degrees(home.TURN),'bounds cm',trail.bounds)
    for tier in range(4):
        raw=home.study(m,tier)
        print('study',tier,len(raw),hashlib.sha256(raw).hexdigest())
        if not tier:
            pivot(raw,m,bind,trail,prior,check.samples(raw,home.ROLES))
            pivot(raw,m,bind,trail,prior,cuts(raw))
        grip(raw,tier,m,trail,reference)
    print('PASS source only, no resident admission')


if __name__=='__main__':
    run(Path(sys.argv[1]),Path(sys.argv[2]))
