"""Read-only tests of the dismount, including the independent ground route."""
import hashlib
from pathlib import Path
import math
import sys
import PineLandingCheck as check
import PineSpringImport as bridge
import PineSpring as spring
import PineWindfall as walk

np,land,require=check.np,check.land,check.require


def transit():
    # Root position and velocity on both sides of the two ballistic joins.
    h=1.e-6
    def position(i,t):return np.array(spring.frame(spring.ROLES[i],t)[0])
    for i in (0,1,2):
        require(np.linalg.norm(position(i,1.)-position(i+1,0.))<1.e-8,'jump at join')
        a=(position(i,1.)-position(i,1.-h))/(h*spring.DURATION[i])
        b=(position(i+1,h)-position(i+1,0.))/(h*spring.DURATION[i+1])
        require(np.linalg.norm(a-b)<.01,'velocity at join')
    for i in range(1,32):
        dt=spring.TIME/32
        acceleration=(position(1,(i-1)/32)-2.*position(1,i/32)+position(1,(i+1)/32))/(dt*dt)
        require(np.linalg.norm(acceleration+981.*np.array(land.UP))<1.e-6,'gravity')
    print('root joins cm/s <.01; launch, touchdown',spring.V0,spring.V1)


def geometry(src):
    _,_,cm,claims,trees,xy=src
    start,end,low,room,residual=walk.approach(src,3.225,-1)
    require(math.dist(end,xy(3.965,-.82))<1.e-8 and room>.36 and residual<.00001,'outbound lane')
    require(np.allclose(land.UP,[a[2] for a in xy.axes],rtol=0.,atol=1.e-10),'up')
    for x in (3.965-.36,3.965,3.965+.36):
        for y in (-.82-.36,-.82,-.82+.36):
            z,e,n=walk.at(cm,xy(x,y))
            require(abs(z-xy.z-walk.dot(land.UP,(x,y)))<1.e-8 and (e,n)==(.0025,0.),'terrain plane')
    radius=.12
    length=math.dist(start,end)
    count=math.ceil(length/.24)
    cuts=[walk.move(start,walk.axis(start,end),(i+.5)*length/count) for i in range(count)]
    margin=min(walk.margin(p,p,claims+trees)-radius-.5*length/count for p in cuts)
    require(margin>.20,'no path back')
    require(walk.approach((src[0],src[1],cm,claims+[(*cuts[0],.01)],trees,xy),3.225,-1)=='claim',
            'negative obstruction accepted')
    print('ground stride',start,end,'portal',low,'discs',count,'margin m',margin)


def probe(wood):
    # Match the extra 24 host sweeps. On each compression interval the
    # centre moves along a straight chord with a nonlinear clock.
    rest=spring.REST
    extremes=[rest,land.frame('WindfallBrace',.35)[0],rest,
              spring.frame('SpruceSpring',.58)[0],rest,spring.AIR]
    tol=.0001
    sag=981.*(spring.TIME/16.)**2/8.
    cuts=[(a,b,5.) for a,b in zip(extremes,extremes[1:])]
    air=[spring.frame('SpruceDrop',j/16.)[0] for j in range(17)]
    cuts.extend((a,b,5.+sag+tol) for a,b in zip(air,air[1:]))
    low=spring.frame('DryCatch',spring.CUSHION_END)[0]
    exit=[spring.TOUCH,low,spring.FINISH,spring.FINISH]
    cuts.extend((a,b,5.) for a,b in zip(exit,exit[1:]))
    floor=min(min(a[2],b[2])-r for a,b,r in cuts)
    shapes=100.*np.array(walk.near_wood(wood))
    margin=min(walk.gap(a,b,part,r) for a,b,r in cuts for part in shapes)
    print('sweep count, ground and wood cm',len(cuts),floor,margin)
    require(len(cuts)==24 and floor>.20 and margin>0.,'body clearance')
    require(spring.TOUCH[2]+.006*spring.V1[2]<5.,'old ground failure disappeared')
    require(walk.gap(air[7],air[8],(*air[8],*air[9],1.),5.)<0.,'air obstruction')


def measured(wood):
    probe(wood)
    import Blowdown
    bodies=100.*np.array(walk.near_wood(wood))
    tiers=[check.bark(Blowdown,k) for k in range(4)]
    raw,source=bridge.source()
    skin=check.Skin(raw)
    m=land.esc['art']['build']()
    bind=land.esc['binding'](m)
    audit=bridge.Catch()
    for role,t,actual in bridge.review['frames'](bridge.LABEL,source):
        audit.frame(role,t,actual)
    # Compare both ends to independently decoded earlier clips, including
    # every skin vertex. Do not just compare the joint count.
    def boundary(raw,roles,role,t):
        mat=next(mat for r,u,mat in check.samples(raw,roles) if r==role and u==t)
        return check.Skin(raw).vertices(mat)
    first=boundary(land.study(m),land.ROLES,'WindfallBrace',1.)
    end=boundary(land.esc['study'](m),land.esc['CLIPS'],'Bound',0.)
    part=m.parts['brush']
    tail=np.all((skin.faces>=part[0]) & (skin.faces<part[1]),axis=1)
    count=held=examined=0
    low=wood_gap=tail_gap=100.
    slack=100.
    contact=seam=0.
    previous=None
    cuts={}
    # All keys and interleaved half phases for the skin and feet. Wood
    # intersections at the sampled spring, release and early flight.
    for role,t,mat in check.samples(raw,spring.ROLES):
        count+=1
        phase=spring.ROLES.index(role)
        tick=round(t*192)
        frame=spring.frame(role,t)
        local=skin.vertices(mat)
        pts=check.place(local,frame)
        if not tick:
            old=first if phase==0 else previous
            seam=max(seam,float(np.linalg.norm(local-old,axis=1).max()))
        previous=local
        _,anchors,free=spring.pose(bind,role,t)
        slack=min(slack,free)
        for joint,goal in anchors.items():
            pos=check.place(100.*np.array(mat[joint])[:,3],frame)
            contact=max(contact,float(np.linalg.norm(goal-pos)))
            held+=1
        if tick%2 and tick//2 in dict(bridge.CUTS)[phase]:
            cuts[role,t]={k:(land.rig['cm'](land.rig['apply'](v,(0.,0.,0.))),None) for k,v in mat.items()}
        if phase>=2:
            require(float(np.max(np.abs(pts[:,:2]-spring.DRY[:2])))<36.,'ground footprint')
        low=min(low,float(pts[:,2].min()))
        if phase<2 and (tick%8==0 or (phase==0 and tick>=180) or (phase==1 and tick<24)):
            tri=pts[skin.faces]
            examined+=1
            wood_gap=min(wood_gap,check.separation(tri,bodies))
            tail_gap=min(tail_gap,check.separation(tri[tail],bodies))
            for tree in tiers:
                require(not check.intersections(tri,tree),'wood at '+role+' '+str(t))
    seam=max(seam,float(np.linalg.norm(previous-end,axis=1).max()))
    print(audit.complete(lambda r,t:cuts[r,t],source[-1]))
    print('skin poses',count,'markers',held,'wood poses',examined,'slack cm',slack)
    print('cm low, capsule, brush, marker, seam',low,wood_gap,tail_gap,contact,seam)
    require(count==772 and held>1700 and slack>1.6 and contact<.03 and seam<.0001,'pose')
    require(low>.02 and wood_gap>.5 and tail_gap>3. and examined>=80,'ground or simple body')
    tri=check.place(first,spring.frame(spring.ROLES[0],0.))[skin.faces]
    for branch in tiers:
        require(check.intersections(tri-(0.,0.,.75),branch),'low control')
    require(pts[:,2].min()<.03,'missed ground negative')
    role=spring.ROLES[2]
    shifted=cuts[role,.5/96].copy()
    shifted['front_left']=((10.,-1.,-1.),None)
    try:audit.frame(role,.5/96,shifted)
    except (AssertionError,ValueError):pass
    else:raise ValueError('bad forepaw control')
    print('PASS serialized dismount, no installation or occupant')


def run(arbor,bodies,live,log):
    for name,expected in (('Blowdown','0dd55982a9c05078d207ed68de6dc9c3e1844eeb'),
                          ('Litter','40655671e9b59f1584a04ed6e57bd26c77c53f66')):
        data=(arbor/(name+'.py')).read_bytes().replace(b'\r\n',b'\n')
        require(hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()==expected
                and name not in sys.modules,'Arbor identity')
    sys.path.insert(0,str(arbor.resolve()))
    header=bodies.read_text(encoding='utf-8')
    require(hashlib.sha256(header.encode()).hexdigest()==
            '5f19c5cce3d9dad0a31f20a1e10b530d474c235d7a0afea82129b9d91a676677','V6 body')
    transit()
    geometry(walk.read(live,log))
    measured(header)


if __name__=='__main__':
    run(*map(Path,sys.argv[1:]))
