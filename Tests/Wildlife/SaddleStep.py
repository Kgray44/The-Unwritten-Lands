"""First step above the registered Saddle grip. No placement or authorization."""
import math
import PineHome as base

esc=base.esc
RAD=16.*base.SCALE
ROLE='SaddleStep'
# Distance up, additional outward and lateral pad displacement (cm).
# The calibrated tree is parent 876185976927, form 101
# at SCALE and PORTAL. Neither the generic Spire nor hollow 105 matches.
STATIONS=(
    ((0,.355,1.2),(2,.445,1.4),(6,.489,1.6),(10,.534,1.8),(14,.578,2.),(16,.527,2.)),
    ((0,.69,0.),(4,.551,0.),(8,.412,0.),(12,.272,0.),(16,.132,0.)),
    ((0,.30,0.),(4,.268,.6),(8,.338,1.),(12,.456,1.3),(16,.501,1.5)),
    ((0,1.77,0.),(2,1.504,0.),(6,1.021,0.),(10,.846,0.),(14,.672,0.),(16,.596,0.)),
)


def travel(t):
    return 16.*base.smooth(0.,1.,t)


def pose(bind,t):
    base.require(0.<=t<=1.,'unknown phase')
    # Alternate diagonal pairs without sliding. Ease off a plant before
    # moving sideways. Lock at the next measured patch before settling.
    d=travel(t)
    turns={}
    locked={}
    slack=100.
    for i,paw in enumerate(base.PAWS):
        offset=.5 if i in (0,3) else 0.
        at,lift=esc['lock'](d,offset)
        stations=STATIONS[i]
        a,b=next((a,b) for a,b in zip(stations,stations[1:]) if a[0]-1.e-8<=at<=b[0]+1.e-8)
        u=(at-a[0])/(b[0]-a[0])
        outward,lateral=(x+(y-x)*u for x,y in zip(a[1:],b[1:]))
        x,_,y=bind[paw]
        arc=y/RAD
        p=(x+at-d,RAD*(math.cos(arc)-1.)+lift+outward,RAD*math.sin(arc)+lateral)
        slack=min(slack,base.land.solve(turns,bind,paw,p,base.axis(0,arc),0.))
        if lift<1.e-8:
            locked[paw]=(round(at),x+at,p[1]+RAD,p[2])
    # Keep the original curl at both seams, with a delayed distal flick.
    envelope=math.sin(math.pi*t)**2
    turns['neck']=base.axis(2,.085*envelope)
    prev=0.
    for i in range(12):
        u=(i+.5)/12.
        angle=.29+2.50*u-.065*u*math.sin(2.1*u)+.10*u*envelope*math.sin(6.*t-2.1*u)
        name='tail_base' if not i else f'tail_{i:02d}'
        turns[name]=base.axis(2,prev-angle)
        prev=angle
    return turns,locked,slack


def upper(bind,t,side):
    # Use the same alert movement, with the actual new loaded feet. The
    # neck, ears, head and brush are the only animated chains here.
    import PineAttend as attend
    q=pose(bind,1.)[0]
    for name,value in attend.reaction(bind,t,side,base.SADDLE).items():
        if name in ('neck','head','ear_left','ear_right') or name.startswith('tail_'):
            q[name]=value
    return q


EXTRA=(ROLE,'SaddleHighLeft','SaddleHighRight')


def study():
    # Keep the existing preview as a byte-checked control, with its actual
    # landing recovery, first catch and both lower glances.
    import PineContinuation as lower
    mesh,bind=lower.test.setup()
    pc=lower.pc
    motions={k:lambda t,name=k:pc.landing.sample(bind,name,t)[0] for k in pc.landing.ROLES}
    motions.update({k:lambda t,name=k:pc.spring.pose(bind,name,t)[0] for k in pc.spring.ROLES})
    motions.update(base.actions(bind,0))
    motions['SpireCatch']=lambda t:base.contact(bind,t,base.SADDLE)[0]
    motions.update(lower.attend.actions(bind,base.SADDLE))
    motions[ROLE]=lambda t:pose(bind,t)[0]
    for role,side in zip(EXTRA[1:],(-1,1)):
        motions[role]=lambda t,side=side:upper(bind,t,side)
    base.require(tuple(motions)==lower.ROLES+EXTRA,'preserve the original eleven actions')
    return base.land.stage['encode'](mesh,motions,'PineSquirrel','PineCoat','PineBody',rate=96)


# Existing private right-hand preview payloads, validated on this parent.
CONTROL={24:'855da66b1ff0beaf495d74d804f4ff0115bdb6e0a3d7a2da7304ae7b1e590d88',
         60:'27531b26b15f1fa21f4123f7425ee32550a267f4bd1d559c5442dfe87b13a5c2'}


def append(prefix,rate,side):
    # The final held grip is sample zero of the climb. Translate along real
    # tree up expressed in fallen coordinates, not world Z in that frame.
    # No rotation, normalization, centre or scale change to the older rows.
    import PineContinuation as lower
    import hashlib
    fmt=lower.FORMAT
    base.require(type(rate) is int and rate in (24,60) and type(side) is int and side in (-1,1),
                 'unsupported rate or side')
    base.require(len(prefix)==fmt.size*{24:77,60:190}[rate] and
                 hashlib.sha256(prefix).hexdigest()==CONTROL[rate],'wrong incoming stance')
    role,phase,*frame=fmt.unpack(prefix[-fmt.size:])
    base.require(role in (9,10) and phase==1. and all(map(math.isfinite,frame)) and
                 abs(math.hypot(*frame[3:6])-1.)<1.e-6,'missing terminal stance')
    def sample(i,u,d):
        p=[x+d*f for x,f in zip(frame[:3],frame[3:6])]
        return fmt.pack(i,u,*p,*frame[3:])
    up,look=rate//2,rate//4
    return b''.join([prefix]+[sample(11,j/up,travel(j/up)) for j in range(1,up+1)]+
                    [sample(12 if side<0 else 13,j/look,16.) for j in range(1,look+1)])
