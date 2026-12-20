"""Original pine squirrel neutral rig and authoring sections, cm, +X nose.

No files, downloads, world actors or editor changes. build() produces an
editable section study. See PineStage for the in-memory glTF representation.
"""
from math import sin, cos, pi, hypot

RUSSET=0xA6532C
HAZEL=0x793B22
CHEST=0xEACFAA
LINING=0xB27B63
SOOT=0x43291E
LIGHT=0xDCA66D
IRIS=0x231A17
CLAW=0x4F3830


def add(a,b): return tuple(x+y for x,y in zip(a,b))
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def mul(a,s): return tuple(x*s for x in a)
def unit(a): return mul(a,1/hypot(*a))
def cross(a,b):
    x,y,z=a
    p,q,r=b
    return y*r-z*q,z*p-x*r,x*q-y*p


class Body:
    def __init__(self):
        self.bind={}
        self.parent={}
        self.points=[]
        self.faces=[]
        self.parts={}

    def joint(self,name,parent,at):
        if name in self.bind or (parent and parent not in self.bind):
            raise ValueError(name)
        self.bind[name]=at
        self.parent[name]=parent

    def loft(self,name,sections,sides=12,guide=(0.,1.,0.)):
        # World-space section data. Each row has a centre, two radii,
        # a landmark or pair of influences, and a radial pigment function.
        first=len(self.points)
        if name in self.parts:
            raise ValueError(name)
        for i,(at,w,h,binding,color) in enumerate(sections):
            d=unit(sub(sections[min(i+1,len(sections)-1)][0],sections[max(0,i-1)][0]))
            up=unit(cross(d,guide))
            right=cross(up,d)
            weights={binding:1.} if isinstance(binding,str) else binding
            if not set(weights)<=self.bind.keys() or abs(sum(weights.values())-1.)>.00001:
                raise ValueError('invalid influence')
            for j in range(sides):
                angle=2*pi*j/sides
                c,s=cos(angle),sin(angle)
                p=add(at,add(mul(right,w*c),mul(up,h*s)))
                shade=color(c,s) if callable(color) else color
                self.points.append((p,shade,weights))
                if i:
                    k=first+i*sides+j
                    l=first+i*sides+(j+1)%sides
                    self.faces.extend(((k-sides,k,l),(k-sides,l,l-sides)))
        last=len(self.points)-sides
        for j in range(1,sides-1):
            self.faces.extend(((first,first+j,first+j+1),(last,last+j+1,last+j)))
        self.parts[name]=(first,len(self.points))


def body(m):
    m.joint('root',None,(0.,0.,0.))
    m.joint('pelvis','root',(-4.1,0.,6.75))
    m.joint('spine','pelvis',(-.8,0.,7.2))
    m.joint('chest','spine',(3.35,0.,6.8))
    m.joint('neck','chest',(5.15,0.,7.65))
    m.joint('head','neck',(6.86,0.,8.6))
    m.joint('nose','head',(10.78,0.,8.24))
    m.joint('jaw','head',(7.43,0.,7.65))
    # Single tapered section run from the rump through shoulder, brow and nose.
    # Last field sets the ventral colour boundary for that station.
    rows=[
        (-8.6,6.72,.55,.78,'pelvis',-.4),(-8.05,6.91,1.92,2.08,'pelvis',-.45),
        (-7.2,7.02,2.68,2.84,'pelvis',-.38),(-5.6,7.15,3.26,3.55,'pelvis',-.29),
        (-4.1,7.24,3.43,3.81,'pelvis',-.23),(-2.6,7.07,3.28,3.68,{'pelvis':.56,'spine':.44},-.21),
        (-1.,6.82,3.06,3.39,'spine',-.28),(.6,6.53,2.84,3.10,{'spine':.63,'chest':.37},-.31),
        (2.,6.41,2.85,3.01,'chest',-.34),(3.48,6.6,2.79,2.97,'chest',-.35),
        (4.45,6.89,2.45,2.7,{'chest':.52,'neck':.48},-.32),
        (5.12,7.49,2.18,2.45,'neck',-.29),(5.67,8.13,2.21,2.41,{'neck':.31,'head':.69},-.31),
        (6.58,8.56,2.44,2.49,'head',-.41),(7.49,8.63,2.36,2.42,'head',-.47),
        (8.23,8.56,2.11,2.17,'head',-.37),(8.98,8.41,1.74,1.61,'head',-.25),
        (9.52,8.14,1.38,1.12,'head',-.23),(10.23,8.09,.93,.72,{'head':.65,'nose':.35},-.35),
        (10.73,8.22,.48,.36,'nose',-.5),(10.98,8.26,.28,.18,'nose',-.5)]
    def hue(x,cut):
        def pigment(c,s):
            if x>10.6: return SOOT
            if s<cut: return CHEST
            if x<5.1 and s<cut+.18: return SOOT
            if x>9.: return LIGHT
            if s>.62: return HAZEL
            return RUSSET
        return pigment
    m.loft('coat',[((x,0.,z),w,h,b,hue(x,k)) for x,z,w,h,b,k in rows],24)
    m.loft('chin',[((x,0,z),w,h,'jaw',CHEST) for x,z,w,h in
                     [(8.,7.14,1.12,.48),(9.1,7.11,.92,.43),(10.22,7.58,.46,.16)]])
    for side,s in (('left',-1),('right',1)):
        ear='ear_'+side
        m.joint(ear,'head',(6.33,s*1.49,9.92))
        m.loft(ear,[((x,s*y,z),w,h,ear,lambda c,t: LINING if t<-.18 else HAZEL)
                    for x,y,z,w,h in [(6.34,1.45,9.64,.54,.27),(6.11,1.78,10.48,.81,.33),
                    (5.93,1.99,11.28,.73,.24),(5.82,2.11,11.75,.42,.14),(5.80,2.14,11.92,.16,.07)]])
        # Light rim, dark limbus, rounded cornea with no painted catchlight.
        m.loft('eye_'+side,[((8.18+dx,s*y,8.99),w,h,'head',col)
               for dx,y,w,h,col in [(-.14,1.64,.88,.79,CHEST),(-.04,1.99,.79,.71,CHEST),
               (.03,2.13,.67,.6,SOOT),(.11,2.27,.56,.49,IRIS),(.16,2.39,.26,.21,IRIS)]],
               16,(1.,0.,0.))
        for i in range(3):
            m.loft('whisker_'+side+str(i),[
                ((9.77,s*.92,7.96+.16*i),.034,.034,'head',SOOT),
                ((10.25-.28*i,s*2.48,8.13+.31*i),.023,.023,'head',SOOT),
                ((10.75-.63*i,s*(4.-i*.23),8.04+.47*i),.009,.009,'head',LIGHT)],5,(0.,0.,1.))


def limbs(m):
    for side,s in (('left',-1),('right',1)):
        for hind in (False,True):
            prefix='rear_' if hind else 'front_'
            pad=prefix+side
            upper=('hip_' if hind else 'shoulder_')+side
            mid=('knee_' if hind else 'elbow_')+side
            end=('hock_' if hind else 'wrist_')+side
            x=-5.1 if hind else 8.2
            y=s*3.38
            if hind:
                a,b,c=(-5.39,s*2.29,6.86),(-2.57,s*2.99,3.39),(-7.15,s*3.28,1.31)
                wide,deep=1.91,2.48
            else:
                a,b,c=(4.95,s*1.98,6.54),(3.72,s*2.83,3.02),(7.02,s*3.2,1.13)
                wide,deep=1.07,1.25
            sole=(x,y,0.)
            m.joint(upper,'pelvis' if hind else 'chest',a)
            m.joint(mid,upper,b)
            m.joint(end,mid,c)
            m.joint(pad,end,sole)
            m.joint('claw_'+pad,pad,(x+1.94,y,0.))
            joint={upper:.48,mid:.52}
            # The long heel and its tendon are separate from the rotating pad.
            m.loft('limb_'+pad,[(add(a,(0,0,1.31)),wide*.65,deep*.67,upper,HAZEL),
                (a,wide,deep,upper,RUSSET),(mul(add(a,b),.5),wide*1.03,deep*.92,upper,RUSSET),
                (b,wide*.63,deep*.46,joint,RUSSET),
                (mul(add(b,c),.5),wide*.47,deep*.31,mid,HAZEL),
                (c,.53,.41,{mid:.4,end:.6},HAZEL)])
            m.loft('heel_'+pad,[(c,.5,.42,end,HAZEL),
                ((.5*(c[0]+x),y,.74),.53,.36,end,LIGHT),
                ((x,y,.43),.49,.28,end,LIGHT)],10)
            m.loft('pad_'+pad,[((x+dx,y,z),w,h,pad,HAZEL)
                  for dx,z,w,h in [(-.49,.45,.43,.28),(.13,.34,.72,.32),(.67,.28,.57,.19)]],10)
            count=5 if hind else 4
            for toe in range(count):
                q=(toe-(count-1)*.5)/((count-1)*.5)
                length=1.94-.41*abs(q)**2
                m.loft('digit_'+pad+str(toe),[
                    ((x+.33,y+q*.43,.31),.145,.142,pad,HAZEL),
                    ((x+.95,y+q*.64,.29),.124,.16,pad,LIGHT),
                    ((x+length-.26,y+q*.74,.23),.081,.12,{pad:.45,'claw_'+pad:.55},CLAW),
                    ((x+length,y+q*.81,.046),.028,.028,'claw_'+pad,CLAW)],7)


def tail(m):
    rows=[]
    parent='pelvis'
    # Straight bind. Resting curl and flight extension belong to the pose.
    widths=(1.18,1.44,1.89,2.35,2.76,3.06,3.23,3.28,3.17,2.97,2.51,1.80,.79)
    for i,w in enumerate(widths):
        name='tail_base' if not i else 'tail_tip' if i==12 else f'tail_{i:02d}'
        p=(-7.75-1.3*i,0.,8.42)
        m.joint(name,parent,p)
        def color(c,s,k=i):
            return CHEST if k==12 else LIGHT if abs(c)>.97 else SOOT if abs(c)>.70 else RUSSET
        rows.append((p,w,w*.61,name,color))
        parent=name
    m.loft('brush',rows,16)


def build():
    m=Body()
    body(m)
    limbs(m)
    tail(m)
    return m
