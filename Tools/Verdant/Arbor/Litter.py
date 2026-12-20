"""A7 woodland litter. Original geometry, local centimetres, tangent Z up.

No scatter, material creation, runtime tick or collision. The support plane
passes through zero. Project field samples onto it only after site approval.
"""
from math import cos, sin, pi, tau, sqrt, hypot
from random import Random

ROOT="/Game/UnwrittenLands/Verdant/Arbor/"
PARENT="/Game/UnwrittenLands/Landscape/M_HerbWind"
SIZES=[1.,.092,.036,.014]
PADDING=(0.,0.,0.)
HABITS={
    "MapleCurl":401, "MapleLace":402, "BirchGold":403, "BirchTorn":404,
    "NeedleCast":405, "ShedSpray":406, "ForkedTwig":407, "StormStick":408,
    "BarkScroll":409, "Punkwood":410
}
OCHRE=(.31,.143,.041)
AMBER=(.33,.212,.084)
ROT=(.091,.045,.019)
CAST=(.123,.073,.028)
BARK=(.114,.055,.021)
PAPER=(.41,.324,.212)


def mul(p,s):
    return tuple(x*s for x in p)


def add(p,q):
    return tuple(x+y for x,y in zip(p,q))


def sub(p,q):
    return tuple(x-y for x,y in zip(p,q))


def mix(p,q,t):
    return add(mul(p,1.-t),mul(q,t))


def cross(p,q):
    a,b,c=p
    x,y,z=q
    return (b*z-c*y,c*x-a*z,a*y-b*x)


def unit(p):
    return mul(p,1./max(1.e-14,hypot(*p)))


class Mesh:
    # The native material reads U<1.5 as a solid blade. UV1 carries tissue
    # identity for a future organic surface, independent of opacity.
    def __init__(self):
        self.points,self.normals,self.colors,self.uv,self.uv1,self.faces=[],[],[],[],[],[]

    def v(self,p,c,u,v,tag=20,n=None):
        i=len(self.points)
        self.points.append(p)
        self.normals.append(n)
        self.colors.append((*c,0.))
        self.uv.append((u,v))
        self.uv1.append((u+tag,v))
        return i

    def quad(self,a,b,c,d):
        self.faces.extend(((a,c,b),(a,d,c)))

    def finish(self):
        # Discard orphan vertices from rotted-out tissue. Native UE uses
        # clockwise faces. Average area-weighted normals on rolled margins.
        sums=[(0.,0.,0.)]*len(self.points)
        used=set()
        for a,b,c in self.faces:
            p=self.points[a]
            n=cross(sub(self.points[c],p),sub(self.points[b],p))
            for i in (a,b,c):
                sums[i]=add(sums[i],n)
                used.add(i)
        keep=sorted(used)
        ids={v:j for j,v in enumerate(keep)}
        self.faces=[tuple(ids[v] for v in face) for face in self.faces]
        self.normals=[self.normals[i] or unit(sums[i]) for i in keep]
        for k in ("points","uv","uv1","colors"):
            data=getattr(self,k)
            setattr(self,k,[data[i] for i in keep])
        return self


def stem(m,path,radii,sides,tint,seed,*,snap=0.,butt=0.,tag=2):
    # Axial bark flutes and a split end with an independent end-grain seam.
    prior=None
    up=(0.,0.,1.)
    for k,(p,radius) in enumerate(zip(path,radii,strict=True)):
        direction=unit(sub(path[min(k+1,len(path)-1)],path[max(0,k-1)]))
        if abs(sum(a*b for a,b in zip(direction,up)))>.98: up=(0.,1.,0.)
        side=unit(cross(up,direction))
        up=cross(direction,side)
        ring=[]
        for j in range(sides+1):
            a=tau*(j%sides)/sides
            v=k/(len(path)-1)
            normal=add(mul(side,cos(a)),mul(up,sin(a)))
            grain=sin(5.*a+seed+.83*v)+.4*sin(3.*a-1.2*v)
            q=add(p,mul(normal,radius*(1.+.07*grain)))
            end=snap if k==len(path)-1 else -butt if k==0 else 0.
            if end:
                q=add(q,mul(direction,end*(.32*sin(a*4.+seed)+.67*cos(3.*a))))
            ring.append(m.v(q,mul(tint,.87+.14*grain+.09*normal[2]),j/sides,v,tag,normal))
        if prior:
            for j in range(sides):m.quad(prior[j],prior[j+1],ring[j+1],ring[j])
        prior=ring
        if not end:continue
        cut=mix(tint,AMBER,.58 if k else .32)
        axis=direction if k else mul(direction,-1.)
        disk=[]
        for j,i in enumerate(ring[:-1]):
            a=tau*j/sides
            disk.append(m.v(m.points[i],mul(cut,.82+.15*sin(a*4.+seed)),
                            .5+.45*cos(a),.5+.45*sin(a),tag,axis))
        heart=m.v(add(p,mul(axis,-.19*abs(end))),cut,.5,.5,tag,axis)
        step=1 if k else -1
        m.faces.extend((heart,disk[(j+step)%sides],disk[j]) for j in range(sides))


def outline(code,lod):
    if code<403:
        # Five major radiating veins. Deep rounded sinuses separate the
        # lobes. Unequal smaller teeth break the sides of each point.
        half=[(0.,9.30),(.15,7.36),(.24,7.84),(.31,6.07),(.41,5.34),
              (.46,5.47),(.59,7.07),(.68,6.87),(.81,8.06),(.91,6.14),
              (1.04,6.3),(1.14,4.56),(1.22,3.64),(1.35,4.02),(1.54,4.52),
              (1.74,3.25),(1.89,3.45),(2.06,2.50),(2.37,1.36),(2.79,.65),(pi,.44)]
        indices=(range(21),(0,1,3,4,6,8,10,12,14,16,18,20),
                 (0,2,4,8,12,14,17,20),(0,4,8,12,14,20))[lod]
        for sign in (1,-1):
            for i in (indices[:-1] if sign>0 else indices[:0:-1]):
                a,r=half[i]
                factor=.91 if code==402 else 1.
                loss=.73 if code==402 and (i,sign) in ((6,1),(8,1),(16,-1)) else 1.
                yield sign*a,r*factor*(1.-.06*sign*sin(5.*a))*loss
    else:
        # Ovate blade. Doubly serrate perimeter, alternating secondary tips.
        n=(72,36,20,10)[lod]
        for j in range(n):
            a=tau*j/n
            tooth=(0.,.061,-.034,.018)[j%4] if lod<2 else 0.
            r=1./sqrt((cos(a)/(4.48 if cos(a)>0. else 2.98))**2+(sin(a)/2.30)**2)
            r*=1.+tooth+.046*sin(3.*a)+.057*cos(5.*a)
            if code==404:
                r*=.84
                if 1.4<a<2.28 or 5.35<a<5.88:r*=.62+.12*sin(11.*a)
            yield a,r


def leaf(m,code,lod):
    maple=code<=402
    rotten=code in (402,404)
    length={401:7.8,402:7.1,403:5.51,404:4.96}[code]
    pivot={401:-3.31,402:-3.08,403:-.94,404:-.79}[code]
    colors={401:OCHRE,402:ROT,403:AMBER,404:CAST}
    ribs=(0.,.81,-.81,1.54,-1.54)
    edge=list(outline(code,lod))
    def point(a,r):
        x,y=pivot+r*cos(a),r*sin(a)
        crease=(.24 if maple else .36)*abs(y)
        curl=(.029 if maple else .065)*y*y*(1.+.46*sin(x+.2*code))
        wave=.13*sin(.81*x-.77*y)+.09*sin(2.2*y+.21*code)
        z=-.23+(crease+curl+wave+.10)*(.64 if rotten else 1.)
        z+=.017*(x-pivot)**2 if maple else .023*x*x
        z+=.11*abs(y)*sin(.4*x+.71*code)
        return (x,y,max(-.23,z))
    def surface(p,c):
        x,y,z=p
        u=.5+.46*y/(6.6 if maple else 3.2)
        return m.v(p,c,u,(x+length)/(2.*length),20)
    tint=colors[code]
    origin=surface(point(0.,0.),mul(tint,.81))
    steps=(8,4,2,1)[lod]
    # Intact spokes separate small patches of missing tissue. Diagonal
    # holes sharing a single vertex would tear a fan apart on import.
    holes=set()
    if rotten and lod<2:
        for i in range(2,len(edge)-1,4):
            a,r=edge[i]
            if any(abs(a-b)<.09 for b in ribs):continue
            row=Random(code+i).randint(steps//2,steps)
            for k in range(row,min(row+1,steps)+1):
                for l in (i,i+1):
                    if abs(sin(edge[l][0]))>.13:holes.add((k,l))
    previous=None
    for j in range(1,steps+1):
        t=j/steps
        row=[]
        for i,(a,r) in enumerate(edge):
            p=point(a,t*r)
            spot=Random(code*8192+i*131+j).random()
            rot=(.75 if spot<(.22 if rotten else .063) else .08)
            rib=any(abs(a-b)<.001 for b in ribs) if maple else abs(sin(a))<.03
            color=mix(tint,(.056,.028,.009),rot)
            row.append(surface(p,mul(color,(1.35 if rib else 1.)*(.87+.21*spot-.12*t))))
        for i in range(len(edge)):
            if previous is None:
                m.faces.append((origin,row[i],row[i-1]))
                continue
            if (j,i) in holes:continue
            m.quad(previous[i-1],row[i-1],row[i],previous[i])
        previous=row
    # A grounded petiole continues into the main vein. Its cap is dark
    # where abscission severed the vascular bundle.
    stem(m,[(-length,.13,.08),(.42*pivot-.58*length,.24,-.19),point(0.,0.)],
         [.074,.061,.054],(6,4,3,3)[lod],mix(tint,AMBER,.25),code,butt=.028)
    if lod>1:return
    for a,r in edge:
        if not (any(abs(a-b)<.001 for b in ribs) if maple else a==0.):continue
        path=[point(a,r*i/steps) for i in range(steps+1)]
        stem(m,path,[.046-.034*i/steps for i in range(steps+1)],3,
             mix(tint,AMBER,.58),code+3,tag=20)
        if not maple and lod==0:
            for i in range(1,6):
                for side in (-1,1):
                    base=path[i]
                    theta,reach=edge[side*(15-2*i)]
                    q=point(theta,.875*reach)
                    x,y,_=mix(base,q,.5)
                    z=point(0.,x-pivot)[2]+.31*abs(y)+.057*y*y
                    stem(m,[base,(x,y,z),q],[.027,.02,.008],3,mix(tint,AMBER,.5),code,tag=20)


def needle(m,p,q,bend,c,lod):
    # Pointed, gently hooked blade with a central keel. A resting blade has
    # one low bend and two raised ends. Attached needles rise from the twig.
    d=unit(sub(q,p))
    side=unit(cross((0.,0.,1.),d))
    if lod>1:
        b=mix(add(p,bend),add(q,bend),.49)
        root=m.v(p,c,.5,0.,6)
        left=m.v(add(b,mul(side,.081)),c,1.,.49,6)
        right=m.v(add(b,mul(side,-.081)),c,0.,.49,6)
        tip=m.v(q,mul(c,1.19),.5,1.,6)
        m.faces.extend(((root,left,right),(left,tip,right)))
        return
    first=m.v(p,c,.5,0.,6)
    prev=None
    for t in ((.18,.49,.81) if not lod else (.49,)):
        mid=add(mix(p,q,t),mul(bend,4.*t*(1.-t)))
        ring=[]
        for k in (-1,0,1):
            pos=add(add(mid,mul(side,k*.067*(1.-.31*t))), (0.,0.,.036 if not k else 0.))
            ring.append(m.v(pos,mul(c,.91+.22*t+(.14 if not k else 0.)),.5+.5*k,t,6))
        if prev:
            for j in range(2):m.quad(prev[j],ring[j],ring[j+1],prev[j+1])
        else:
            m.faces.extend(((first,ring[1],ring[0]),(first,ring[2],ring[1])))
        prev=ring
    tip=m.v(q,mul(c,1.19),.5,1.,6)
    m.faces.extend(((prev[0],prev[1],tip),(prev[1],prev[2],tip)))


def fall(m,lod):
    # Small groups from the same shed shoot with a few outliers.
    for j in range((33,26,20,14)[lod]):
        r=Random(7767+j).uniform
        x,y,a=((-.8,1.5,-.78),(3.4,-2.8,.35),(-4.1,-.2,1.94))[j%3]
        t=a+r(-.91,.91)
        x+=r(-3.5,3.5)
        y+=r(-3.,3.)
        span=r(1.16,1.64)
        p=(x,y,r(.16,.29))
        q=(x+span*cos(t),y+span*sin(t),r(.18,.28))
        needle(m,p,q,(.04,-.053,-.203-.5*(p[2]+q[2])),mul(CAST,r(.61,1.81)),lod)


def spray(m,lod):
    # A short broken shoot retaining dry lateral sprays and bare pegs.
    rail=[(-8.,-.6,.04),(-4.1,-.17,-.14),(.8,.64,.13),(5.2,1.,.42),(8.7,.9,.03)]
    sides=(7,5,4,3)[lod]
    stem(m,rail,[.28,.245,.186,.14,.09],sides,BARK,62,snap=.22)
    for i,(u,sign) in enumerate(((1,-1),(2,1),(2,-1),(3,1))):
        p=rail[u]
        q=add(p,(3.4+cos(3.*i),sign*(2.9+.7*sin(i)),.36+.43*i))
        tip=add(q,(.83,sign*.64,.24))
        stem(m,[p,q,tip],[.16,.09,.044],sides,CAST,72+i)
        for j in range(16):
            if lod==1 and j%5==2 or lod==2 and j%4 in (1,2) or lod==3 and j%8 not in (0,3):continue
            r=Random(3200+32*i+j).uniform
            k=1 if j%2 else -1
            t=(j+r(.22,.87))/16.
            start=mix(p,q,t)
            a=sign*.77+k*r(.72,1.22)
            d=r(.96,1.46)
            end=add(start,(d*cos(a),d*sin(a),r(.14,.81)))
            needle(m,start,end,(0.,0.,-.12),mul(CAST,r(.67,1.5)),lod)
        if lod==0:
            for j in range(5):
                v=mix(q,tip,j/5)
                stem(m,[v,add(v,(.04,.09*sin(j*3.),.11))],[.04,.017],3,AMBER,j)


def branch(m,code,lod):
    heavy=code==408
    n=(10,7,5,3)[lod]
    radius=.91 if heavy else .47
    tint=CAST if heavy else BARK
    x=22.3 if heavy else 15.1
    path=[(-x,.22,.94*radius),(-.74*x,-.64,.27*radius),(-.39*x,.14,1.23*radius),
          (.01*x,1.1,1.49*radius),(.42*x,.72,.84*radius),(.78*x,-.66,-.06*radius),
          (x,-1.29,.32*radius)]
    scale=[1.21,1.14,.95,.79,.72,.56,.43]
    keep=range(7) if lod<3 else (0,1,3,5,6)
    stem(m,[path[i] for i in keep],[radius*scale[i] for i in keep],n,tint,code,
         snap=1.13*radius,butt=.84*radius)
    for i in range(3 if heavy else 2):
        start=path[3 if i==0 else 5 if i==1 else 2]
        if i==2 and lod==3:start=mix(path[1],path[3],.35/.75)
        side=1 if i==0 else -1
        d=(.53 if not i else .25)*x
        mid=add(start,(d*.49,side*d*.85,d*.11))
        tip=add(mid,(d*.71,side*d*.35,d*.06))
        stem(m,[start,mid,tip],[radius*.63,radius*.37,radius*.17],max(n-2,3),
             mul(tint,.92),code+i,snap=.21*radius)
        if lod<2 and not i:
            start=mix(start,mid,.71)
            stem(m,[start,add(start,(-.48,1.41,d*.21))],[.21,.12],4,tint,17,snap=.14)
    if lod>1:return
    # Wood fibres split along the axis instead of ending in an even disc.
    for j in range(7 if not lod else 3):
        r=Random(code*3+j).uniform
        a=j*2.39996
        heel=add(path[-1],(-.48,.21*radius*cos(a),.21*radius*sin(a)))
        tip=add(heel,(r(.84,1.72),.34*radius*cos(a),.31*radius*sin(a)))
        stem(m,[heel,tip],[.094*radius,.018],3,mix(AMBER,tint,r(.2,.8)),j)
    if lod:return
    for k in (1,2,3,4):
        p,q=path[k],path[k+1]
        for j in range(3):
            a=.71*j+.47*k
            scale0=scale[k]*radius
            scale1=scale[k+1]*radius
            off=(0.,.91*cos(a),.91*sin(a))
            origin=add(p,mul(off,scale0*.84))
            end=add(q,mul(off,scale1*.87))
            ridge=add(mix(origin,end,.58),mul(off,.34*scale0))
            stem(m,[origin,ridge,end],[.13*radius,.11*radius,.06*radius],4,
                 mix(tint,ROT,.6),k+j)


def scroll(m,lod):
    # Papery tangential curl. A broken lip peels back over the ochre fibre
    # layer. Negative lenticel flecks run across the growth axis.
    width=(20,12,8,5)[lod]
    length=(17,11,6,3)[lod]
    prev=None
    for i in range(length+1):
        t=i/length
        row=[]
        for j in range(width+1):
            u=j/width
            a=-1.59+4.75*u+.33*sin(t*4.1+u)
            r=1.32+.16*sin(t*6.8)+.24*u
            x=11.7*(t-.5)+.19*sin(11.*u+2.*t)+.27*cos(25.*u)
            y=r*sin(a)-.28*x
            z=r*(1.-cos(a))-.31+.067*sin(t*7.)
            color=mix(PAPER,CAST,.22+.17*cos(2.4*t+4.*u)+.15*u)
            if i in (0,length):color=mul(color,.65)
            if i%3==1 and (i*7+j)%11<3:color=mul(color,.24)
            row.append(m.v((x,y,z),color,u,t,4))
        if prev:
            for j in range(width):
                if lod<2 and j==width-1 and .31<t<.49:continue
                m.quad(prev[j],row[j],row[j+1],prev[j+1])
        prev=row


def punk(m,lod):
    # Decomposing heartwood with split axial fibres and a short shelf
    # fungus community attached to the damp upper side.
    n=(12,8,6,4)[lod]
    path=[(-12.43,.4,1.24),(-6.,.19,1.17),(-1.,-.38,1.57),(5.,-.92,1.27),(10.,-.68,.64)]
    stem(m,path,[1.59,1.93,2.41,1.75,1.19],n,ROT,482,snap=1.85,butt=1.27,tag=0)
    for i in range((13,8,5,3)[lod]):
        a=.13+2.94*i/(13 if lod==0 else (8,5,3)[lod-1])
        r=Random(840+i).uniform
        y,z=cos(a),sin(a)
        p=[(-8.,y*1.11,.91+z*.97),(-.6,y*2.46-.48,1.56+z*2.54),
           (6.,y*1.49-.92,.97+z*1.72),(r(8.7,11.7),y*1.59-.73,.79+z*1.38)]
        stem(m,p,[.24,.44,.29,.14],max(3,n//2),mul(ROT,r(.7,1.82)),i+18,snap=.83)
    if lod==3:return
    for j in range(4):
        c=(-3.3+j*1.71,1.31,2.26+.52*sin(j))
        radius=1.3-.13*j
        m0=m.v(add(c,(0.,-.78,-.28)),CAST,.5,.0,14)
        prev=None
        count=(12,7,4)[lod]
        for k in range(count+1):
            a=pi*k/count
            off=(radius*cos(a),radius*sin(a),.16+.09*sin(5.*a))
            row=[m.v(add(c,mul(off,t)),color,k/count,t,14)
                 for t,color in ((.58,CAST),(.91,BARK),(1.,AMBER))]
            if prev:
                m.faces.append((m0,row[0],prev[0]))
                for w in range(2):m.quad(prev[w],prev[w+1],row[w+1],row[w])
            prev=row


def model(name,lod):
    if lod not in range(4):raise ValueError("unknown litter tier")
    code=HABITS[name]
    m=Mesh()
    if code<405:leaf(m,code,lod)
    elif code==405:fall(m,lod)
    elif code==406:spray(m,lod)
    elif code<409:branch(m,code,lod)
    elif code==409:scroll(m,lod)
    else:punk(m,lod)
    return m.finish()
